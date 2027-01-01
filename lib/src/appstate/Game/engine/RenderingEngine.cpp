#include "appstate/Game/engine/RenderingEngine.hpp"
#include "appstate/Game/definitions/Constants.hpp"
#include "appstate/Game/enums/Hud.hpp"
#include "gui/Icon.hpp"
#include "misc/Finally.hpp"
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
    , hudCamera(
          sf::FloatRect { { 0.f, 0.f }, { 1.f, 1.f } },
          INTERNAL_GAME_RESOLUTION)
    , touchInputCamera(
          sf::FloatRect { { 0.f, 0.f }, { 1.f, 1.f } },
          sf::Vector2f(settings.video.resolution.get()))
    , text(resmgr.get<sf::Font>(FONT_NAME))
    , hudRenderer(resmgr, atlas, scene, strings)
    , pipeline(atlas.atlas.getTexture())
    , lightPipeline(atlas.atlas.getTexture(), sf::BlendAdd)
    , tilesClip(atlas.atlas.getClip(atlas.tilesLocation))
    , iconsClip(atlas.atlas.getClip(atlas.iconsLocation))
{
    resmgr.getMutable<sf::Font>(FONT_NAME).setSmooth(false);
}

void RenderingEngine::update(const dgm::Time& time)
{
    fpsCounter.update(time.getDeltaTime());
    blinker.update(time.getElapsed());

    // Make sure player legs are always "facing" the same way as player does
    if (scene.playerEntityLower != entt::null)
    {
        scene.actors.get<Collider>(scene.playerEntityLower)
            .setPosition(
                scene.actors.get<Collider>(scene.playerEntity).getPosition());
        scene.actors.get<LookDirection>(scene.playerEntityLower) =
            scene.actors.get<LookDirection>(scene.playerEntity);
    }
}

void RenderingEngine::draw(dgm::Window& window)
{
    // Render the game world
    window.setViewFromCamera(scene.worldCamera);
    renderWorld(window);

    // Render everything hud-related
    window.setViewFromCamera(hudCamera);
    hudRenderer.renderHud(window);

    const bool renderAnyTouchControls = settings.input.showTouchControls
#ifdef ANDROID
                                        || true
#endif
        ;

    if (renderAnyTouchControls)
    {
        window.setViewFromCamera(touchInputCamera);
        hudRenderer.renderTouchControls(window, settings.input.showTouchControls);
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

    const auto activeWeapon = scene.actors.get<WeaponInventory>(scene.playerEntity).activeWeapon;

    pipeline.addFace(
        playerPosition
            + scene.actors.get<LookDirection>(scene.playerEntity).get(),
        sf::FloatRect {
            atlas.atlas.getClip(atlas.crosshairsLocation).getFrame(activeWeapon) });

    addParticlesToPipeline();

    pipeline.renderTo(window);

#ifdef RENDER_LIGHTS
    renderLights(window);
#endif

    if (scene.interactionTrigger)
    {
        hudRenderer.renderInteractPrompt(window, playerPosition);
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
    blackRect.setSize(INTERNAL_GAME_RESOLUTION * scene.currentZoomLevel);
    blackRect.setPosition(
        scene.worldCamera.getCurrentView().getCenter()
        - blackRect.getSize() / 2.f);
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
