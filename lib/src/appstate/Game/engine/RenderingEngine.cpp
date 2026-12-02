#include "appstate/Game/engine/RenderingEngine.hpp"
#include "appstate/Game/definitions/Constants.hpp"
#include "appstate/Game/enums/Hud.hpp"
#include "gui/Icon.hpp"
#include "misc/Finally.hpp"
#include "rendering/CameraFactory.hpp"
#include <cmath>

RenderingEngine::RenderingEngine(
    dgm::ResourceManager& resmgr,
    GameScene& scene,
    const GameTextureAtlas& atlas,
    const AppSettings& settings,
    const TouchController& touchController,
    const StringProvider<StringId>& strings) noexcept
    : scene(scene)
    , atlas(atlas)
    , settings(settings)
    , touchController(touchController)
    , strings(strings)
    , resmgr(resmgr)
    , worldCamera(CameraFactory::createFullscreenCamera(
          sf::Vector2f(settings.video.resolution.get()),
          INTERNAL_GAME_RESOLUTION))
    , hudCamera(
          sf::FloatRect { { 0.f, 0.f }, { 1.f, 1.f } },
          INTERNAL_GAME_RESOLUTION)
    , touchInputCamera(
          sf::FloatRect { { 0.f, 0.f }, { 1.f, 1.f } },
          sf::Vector2f(settings.video.resolution.get()))
    , viewportCollider({ 0.f, 0.f }, { 1.f, 1.f })
    , text(resmgr.get<sf::Font>(FONT_NAME))
    , hudSprite(atlas.atlas.getTexture())
    , pipeline(atlas.atlas.getTexture())
    , lightPipeline(atlas.atlas.getTexture(), sf::BlendAdd)
    , tilesClip(atlas.atlas.getClip(atlas.tilesLocation))
    , hudClip(atlas.atlas.getClip(atlas.hudLocation))
    , iconsClip(atlas.atlas.getClip(atlas.iconsLocation))
    , modulesClip(atlas.atlas.getClip(atlas.modulesLocation))
    , cameraPosition(
          scene.actors.get<Collider>(scene.playerEntity).getPosition())
    , zoomHandler(scene.survivalGameDirector)
{
    resmgr.getMutable<sf::Font>(FONT_NAME).setSmooth(false);
    setCameraPosition(
        scene.actors.get<Collider>(scene.playerEntity).getPosition());
}

void RenderingEngine::lateUpdate(const dgm::Time& time)
{
    worldCamera.update(time);
    fpsCounter.update(time.getDeltaTime());
    timeElapsed += time.getDeltaTime();
    blinker.update(time.getElapsed());

    updateCameraPosition(time);

    if (scene.playerEntityLower != entt::null)
    {
        scene.actors.get<Collider>(scene.playerEntityLower)
            .setPosition(
                scene.actors.get<Collider>(scene.playerEntity).getPosition());
        scene.actors.get<LookDirection>(scene.playerEntityLower) =
            scene.actors.get<LookDirection>(scene.playerEntity);
    }
}

void RenderingEngine::updateCameraPosition(const dgm::Time& time)
{
    const auto offset =
        dgm::Math::toUnit(
            scene.actors.get<LookDirection>(scene.playerEntity).get())
        * (settings.input.cameraFollowsCrosshair ? 50.f : 0.f);
    const auto newCameraPosition =
        scene.actors.get<Collider>(scene.playerEntity).getPosition() + offset;

    const auto directionToNew = newCameraPosition - cameraPosition;

    cameraPosition +=
        dgm::Math::toUnit(directionToNew)
        * std::clamp(directionToNew.length(), 0.f, 512.f * time.getDeltaTime());

    setCameraPosition(cameraPosition);

    zoomHandler.update(time.getElapsed(), worldCamera);
}

void RenderingEngine::draw(dgm::Window& window)
{
    // Render the game world
    window.setViewFromCamera(worldCamera);
    renderWorld(window);

    // Render everything hud-related
    window.setViewFromCamera(hudCamera);
    renderHud(window);

    const bool renderAnyTouchControls = settings.input.showTouchControls
#ifdef ANDROID
                                        || true
#endif
        ;

    if (renderAnyTouchControls)
    {
        window.setViewFromCamera(touchInputCamera);
        renderTouchControls(window, settings.input.showTouchControls);
    }
}

void RenderingEngine::renderWorld(dgm::Window& window)
{
    pipeline.clear();

    addLevelFacesToPipeline();

    for (auto&& face : getActorFaces())
        pipeline.addFace(
            { face.origin.x, face.origin.y },
            face.texUvs,
            face.rotation,
            face.scale,
            face.color);

    // Render crosshair
    const auto playerPosition =
        scene.actors.get<Collider>(scene.playerEntity).getPosition();

    pipeline.addFace(
        playerPosition
            + scene.actors.get<LookDirection>(scene.playerEntity).get(),
        sf::FloatRect {
            atlas.atlas.getClip(atlas.crosshairsLocation).getFrame(0) });

    addParticlesToPipeline();

    pipeline.renderTo(window);

    renderLights(window);

    // Render interact prompt
    if (scene.interactionTrigger)
    {
        text.setString(strings.getString(StringId::Interact));
        text.setPosition(
            playerPosition - textBounds.getGlobalBounds(text) / 2.f
            - sf::Vector2f(0.f, 25.f));
        window.draw(text);
    }

    if (settings.video.renderColliders) renderColliders(window);
}

void RenderingEngine::addLevelFacesToPipeline()
{
    for (auto y = 0u, idx = 0u; y < scene.levelMesh.getDataSize().y; ++y)
    {
        for (auto x = 0u; x < scene.levelMesh.getDataSize().x; ++x, ++idx)
        {
            auto pos = sf::Vector2f(scene.levelMesh.getVoxelSize()) / 2.f
                       + sf::Vector2f {
                            static_cast<float>(x),
                            static_cast<float>(y),
                        }.componentWiseMul(
                           sf::Vector2f(scene.levelMesh.getVoxelSize()));
            if (!isObjectVisible(dgm::Circle(pos, 16.f))) continue;

            pipeline.addFace(
                pos,
                sf::FloatRect(
                    tilesClip.getFrame(std::abs(scene.levelMesh[idx]))));

            pipeline.addFace(
                pos,
                sf::FloatRect(
                    tilesClip.getFrame(std::abs(scene.decorationsMesh[idx]))));
        }
    }
}

void RenderingEngine::addParticlesToPipeline()
{
    for (auto&& [entity, system] : scene.actors.view<ParticleSystem>().each())
    {
        for (auto&& particle : system.particles)
        {
            // if particles stop rendering then it is because atlas texture
            // clanged and the white pixel is no longer at the same coords.

            pipeline.addFace(
                particle.position,
                sf::FloatRect {
                    { 197.f, 198.f },
                    { 1.f, 1.f },
                },
                sf::degrees(0.f),
                particle.size,
                particle.color);
        }
    }
}

void RenderingEngine::renderColliders(dgm::Window& window)
{
    for (auto&& [entity, collider] : scene.actors.view<Collider>().each())
    {
        std::visit(
            overloads {
                [&](const dgm::Circle& c)
                { c.debugRender(window, sf::Color(255, 0, 0, 64)); },
                [&](const dgm::Rect& r)
                { r.debugRender(window, sf::Color(255, 0, 0, 64)); },
            },
            collider.shape);
    }
}

void RenderingEngine::renderLights(dgm::Window& window)
{
    sf::RectangleShape blackRect;
    blackRect.setFillColor(sf::Color { 0, 0, 0, 128 });
    blackRect.setSize(INTERNAL_GAME_RESOLUTION * zoomHandler.getCurrentZoom());
    blackRect.setPosition(
        worldCamera.getCurrentView().getCenter() - blackRect.getSize() / 2.f);
    window.getSfmlWindowContext().draw(blackRect, sf::BlendAlpha);

    lightPipeline.clear();

    for (auto&& light : scene.lights)
    {
        lightPipeline.addFace(
            light.position,
            sf::FloatRect { atlas.atlas.getClip(atlas.lightsLocation)
                                .getFrame(light.spriteId) },
            sf::degrees(0),
            sf::Vector2f { 1.f, 1.f },
            light.color);
    }

    for (auto&& [entity, collider, light] :
         scene.actors.view<Collider, BoundLightEmitter>().each())
    {
        lightPipeline.addFace(
            collider.getPosition(),
            sf::FloatRect { atlas.atlas.getClip(atlas.lightsLocation)
                                .getFrame(light.lightSpriteId) },
            sf::degrees(0),
            sf::Vector2f { 1.f, 1.f },
            light.color);
    }

    lightPipeline.renderTo(window);
}

void RenderingEngine::renderHud(dgm::Window& window)
{
    const auto hudOrigin =
        sf::Vector2f { INTERNAL_GAME_RESOLUTION.x - hudClip.getFrameSize().x,
                       0.f };

    renderHudBackgroundAndHealth(hudOrigin, window);
    renderHudReloadTimeAndModules(hudOrigin, window);
    renderHudReviveIcon(hudOrigin, window);
    renderHudStrings(window);
    renderHudNavigationArrows(window);
}

void RenderingEngine::renderHudBackgroundAndHealth(
    const sf::Vector2f& hudOrigin, dgm::Window& window)
{
    hudSprite.setTextureRect(hudClip.getFrame(Hud::Background));
    hudSprite.setPosition(hudOrigin);
    window.draw(hudSprite);

    const auto&& healthComponent =
        scene.actors.try_get<Health>(scene.playerEntity);
    const int health = std::clamp(
        healthComponent ? healthComponent->value : 0,
        0,
        scene.playerInventory.playerMaxHealth);
    const auto twelfth = (12 * health) / scene.playerInventory.playerMaxHealth;
    hudSprite.setTextureRect(
        hudClip.getFrame(std::to_underlying(Hud::Health1) + twelfth - 1));
    window.draw(hudSprite);
}

void RenderingEngine::renderHudReloadTimeAndModules(
    const sf::Vector2f& hudOrigin, dgm::Window& window)
{
    const auto& weaponInventory =
        scene.actors.get<WeaponInventory>(scene.playerEntity);
    const auto activeWeapon =
        weaponInventory.weapons[weaponInventory.activeWeapon];
    const auto cooldownFactor =
        (activeWeapon.cooldown - activeWeapon.timeTillFire)
        / activeWeapon.cooldown;

    // Render reload time
    auto&& reloadShape = sf::RectangleShape({ cooldownFactor * 50.f, 3.f });
    reloadShape.setFillColor(COLOR_PURPLE);
    reloadShape.setPosition(hudOrigin + sf::Vector2f { 4.f, 22.f });
    window.draw(reloadShape);

    // Render used modules:
    const auto& activeWeaponConfig =
        scene.playerInventory.loadout.weapons[weaponInventory.activeWeapon];
    for (auto&& [idx, module] :
         std::views::enumerate(activeWeaponConfig.modules))
    {
        if (module == WeaponModule::None) continue;
        hudSprite.setTextureRect(
            modulesClip.getFrame(std::to_underlying(module)));
        hudSprite.setPosition(
            hudOrigin + sf::Vector2f { 1.f + idx * 20.f, 1.f });
        window.draw(hudSprite);
    }
}

void RenderingEngine::renderHudReviveIcon(
    const sf::Vector2f& hudOrigin, dgm::Window& window)
{
    if (!scene.playerInventory.emergencyReviveActive) return;

    auto&& iconClip = atlas.atlas.getClip(atlas.reviveIconLocation);
    hudSprite.setTextureRect(iconClip.getFrame(0));
    hudSprite.setPosition({
        hudOrigin.x - iconClip.getFrameSize().x,
        hudOrigin.y,
    });
    window.draw(hudSprite);
}

void RenderingEngine::renderHudStrings(dgm::Window& window)
{
    text.setCharacterSize(FONT_BASE_HEIGHT);
#ifdef _DEBUG
    text.setPosition({ 10.f, 2.f });
    text.setString(fpsCounter.getText());
    window.draw(text);
#endif

    if (scene.survivalGameDirector)
    {
        auto& context = scene.survivalGameDirector->getContext();

        if (context.state == SurvivalModeState::WaitingForNextWave)
        {
            text.setString(uni::format(
                "Next wave in: {}s",
                std::ceil(context.timeTillNextWave.asSeconds())));
            text.setPosition({ (INTERNAL_GAME_RESOLUTION.x
                                - textBounds.getGlobalBounds(text).x)
                                   / 2.f,
                               2.f });
            window.draw(text);
        }
        else
        {
            text.setString(uni::format("Wave: {}", context.wave));
            text.setPosition({ (INTERNAL_GAME_RESOLUTION.x
                                - textBounds.getGlobalBounds(text).x)
                                   / 2.f,
                               2.f });
            window.draw(text);

            text.setString(uni::format(
                "{} / {}",
                context.enemiesKilledInCurrentWave,
                context.enemiesInCurrentWave));
            text.setPosition({ (INTERNAL_GAME_RESOLUTION.x
                                - textBounds.getGlobalBounds(text).x)
                                   / 2.f,
                               11.f });
            window.draw(text);
        }
    }

    if (scene.hudMessage.displayTime > sf::Time::Zero)
    {
        const auto fadeOutFactor =
            std::clamp(scene.hudMessage.displayTime.asSeconds(), 0.f, 0.5f)
            / 0.5f;

        text.setString(scene.hudMessage.text);
        text.setPosition(
            { (INTERNAL_GAME_RESOLUTION.x - textBounds.getGlobalBounds(text).x)
                  / 2.f,
              INTERNAL_GAME_RESOLUTION.y * 2.f / 3.f });

        const auto originalColor = text.getFillColor();
        auto newColor = originalColor;
        newColor.a = static_cast<uint8_t>(255 * fadeOutFactor);

        text.setFillColor(newColor);
        window.draw(text);

        text.setFillColor(originalColor);
    }
}

void RenderingEngine::renderHudNavigationArrows(dgm::Window& window)
{
    if (!scene.survivalGameDirector) return;
    auto&& context = scene.survivalGameDirector->getContext();

    // If we are at the start of the wave, skip
    if (context.state != SurvivalModeState::WaitingForEnemiesToDie) return;

    const auto enemyCount = context.enemiesSpawnedInCurrentWave
                            - context.enemiesKilledInCurrentWave;
    if (enemyCount > SHOW_DIRECTIONS_TO_ENEMIES_THRESHOLD) return;
    const auto playerPosition =
        scene.actors.get<Collider>(scene.playerEntity).getPosition();

    for (auto&& [_, collider] : scene.actors.view<EnemyTag, Collider>().each())
    {
        auto direction =
            dgm::Math::toUnit(collider.getPosition() - playerPosition);

        auto&& redArrow = atlas.atlas.getClip(atlas.redArrowLocation);
        hudSprite.setTextureRect(redArrow.getFrame(0));
        hudSprite.setOrigin(sf::Vector2f(redArrow.getFrameSize() / 2u));
        hudSprite.setPosition(
            INTERNAL_GAME_RESOLUTION / 2.f + direction * 50.f);
        hudSprite.setRotation(direction.angle());
        window.draw(hudSprite);

        hudSprite.setRotation(sf::degrees(0.f));
        hudSprite.setOrigin({ 0.f, 0.f });
    }
}

void RenderingEngine::renderTouchControls(
    dgm::Window& window, const bool renderAllTouchControls)
{
    [[maybe_unused]] auto&& finally =
        Finally([this] { hudSprite.setScale({ 1.f, 1.f }); });

    auto& model = touchController.getTouchModel();
    dgm::Circle thumb({ 0.f, 0.f }, 16.f);
    const auto buttonRadius = model.objects[2].touchArea.getRadius() * 0.8f;
    const auto cornerOffset = sf::Vector2f { buttonRadius, buttonRadius };

    const auto scale = 2 * buttonRadius / iconsClip.getFrameSize().x;
    hudSprite.setScale({ scale, scale });

    // Third object is pause
    hudSprite.setTextureRect(iconsClip.getFrame(Icon::Pause2));
    hudSprite.setPosition(
        model.objects[2].touchArea.getPosition() - cornerOffset);
    window.draw(hudSprite);

    if (!renderAllTouchControls) return;

    // First two objects are joysticks
    for (auto&& object : model.objects | uni::views::take(2))
    {
        object.touchArea.debugRender(window, sf::Color(128, 128, 128, 128));
        thumb.setPosition(object.touchPosition);
        thumb.debugRender(window, sf::Color(128, 128, 128));
    }

    // Fourth is swap
    if (scene.playerInventory.loadout.weapons.size() > 1)
    {
        model.objects[3].touchArea.debugRender(
            window, sf::Color(128, 128, 128, 128));
        hudSprite.setTextureRect(iconsClip.getFrame(Icon::Swap));
        hudSprite.setPosition(
            model.objects[3].touchArea.getPosition() - cornerOffset);
        window.draw(hudSprite);
    }

    // Fifth is interact
    if (scene.interactionTrigger)
    {
        model.objects[4].touchArea.debugRender(
            window, sf::Color(128, 128, 128, 128));
        hudSprite.setTextureRect(iconsClip.getFrame(Icon::Hand));
        hudSprite.setPosition(
            model.objects[4].touchArea.getPosition() - cornerOffset);
        window.draw(hudSprite);
    }
}

sf::Angle
RenderingEngine::getEntityRotation(entt::entity entity, EntityKind kind) const
{
    if (kind != EntityKind::Projectile) return sf::degrees(0);
    const auto forward = scene.actors.get<PhysicsBody>(entity).forward;
    return forward.lengthSquared() > 0.f ? forward.angle() : sf::degrees(0);
}

std::vector<Face> RenderingEngine::getActorFaces() const
{
    std::vector<Face> faces;

    for (auto&& [entity, collider, skin, zIndex] :
         scene.actors.view<Collider, Skin, ZIndex>().each())
    {
        // Skip rendering player when invincible on odd blinker intervals
        if (skin.skinType == SkinType::PlayerDefault
            || skin.skinType == SkinType::PlayerLower) [[unlikely]]
        {
            if (scene.actors.any_of<StatusEffectInvincibility>(
                    scene.playerEntity)
                && !blinker.isOn())
            {
                continue;
            }
        }

        bool flipX = false;
        if (auto lookDirection = scene.actors.try_get<LookDirection>(entity))
        {
            flipX = lookDirection->get().dot(sf::Vector2f(1.f, 0.f)) >= 0.f;
        }

        const auto position = std::visit(
            overloads {
                [&](const dgm::Circle& c) -> std::optional<sf::Vector2f>
                {
                    if (!isObjectVisible(c)) return std::nullopt;
                    return c.getPosition();
                },
                [&](const dgm::Rect& r) -> std::optional<sf::Vector2f>
                {
                    if (!isObjectVisible(r)) return std::nullopt;
                    return r.getCenter();
                },
            },
            collider.shape);

        if (position)
        {
            faces.push_back(Face {
                .origin = *position + skin.spriteOriginOffsetFromCollider,
                .sort =
                    SortCoords {
                        .y = position->y,
                        .z = static_cast<float>(zIndex.get()),
                    },
                .texUvs = getFrame(
                    skin.skinType,
                    skin.animation.getStateName(),
                    skin.animation.getCurrentFrameIndex()),
                .scale =
                    sf::Vector2f {
                        flipX ? -1.f : 1.f,
                        1.f,
                    }
                    * skin.scale,
                .rotation = getEntityRotation(entity, skin.kind),
                .color = scene.actors.any_of<StatusEffectFrozen>(entity)
                             ? sf::Color(64, 128, 255, 255)
                             : sf::Color::White,
            });
        }
    }

    std::ranges::sort(faces, std::less<Face> {});

    return faces;
}

void RenderingEngine::setCameraPosition(const sf::Vector2f& position)
{
    viewportCollider.setSize(
        (INTERNAL_GAME_RESOLUTION + sf::Vector2f({ 128.f, 128.f }))
        * zoomHandler.getCurrentZoom());
    worldCamera.setPosition(position);
    viewportCollider.setPosition(position - viewportCollider.getSize() / 2.f);
}
