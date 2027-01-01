#include "appstate/Game/utility/HudRenderingUtility.hpp"
#include "appstate/Game/enums/Hud.hpp"
#include "gui/Icon.hpp"
#include "misc/Finally.hpp"
#include <format>
#include <ranges>

void HudRenderingUtility::renderHud(dgm::Window& window)
{
    const bool hasTwoWeapons = scene.playerInventory.loadout.weapons.size() == 2;
    const auto hudOrigin =
        sf::Vector2f { INTERNAL_GAME_RESOLUTION.x - hudClip.getFrameSize().x,
                       0.f };

    renderHudBackgroundAndHealth(hudOrigin, window, hasTwoWeapons);
    renderHudReloadTimeAndModules(hudOrigin, window, hasTwoWeapons);
    renderHudReviveIcon(hudOrigin, window);
    renderHudStrings(window);
    renderHudNavigationArrows(window);
}

void HudRenderingUtility::renderInteractPrompt(
    dgm::Window& window,
    const sf::Vector2f& origin)
{
    text.setString(strings.getString(StringId::Interact));
        text.setPosition(
            origin - textBounds.getGlobalBounds(text) / 2.f
            - sf::Vector2f(0.f, 25.f));
        window.draw(text);
}

void HudRenderingUtility::renderTouchControls(
    dgm::Window& window,
    const TouchController& touchController,
    const bool renderAllTouchControls)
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

void HudRenderingUtility::renderHudBackgroundAndHealth(
    const sf::Vector2f& hudOrigin,
    dgm::Window& window,
    const bool hasTwoWeapons)
{
    hudSprite.setTextureRect(hudClip.getFrame(
        hasTwoWeapons ? Hud::Background2
                      : Hud::Background));
    hudSprite.setPosition(hudOrigin);
    window.draw(hudSprite);

    const auto&& healthComponent =
        scene.actors.try_get<Health>(scene.playerEntity);
    const int health = std::clamp(
        healthComponent ? healthComponent->value : 0,
        0,
        scene.playerInventory.maxHealth);
    const auto twelfth = (12 * health) / scene.playerInventory.maxHealth;
    hudSprite.setTextureRect(
        hudClip.getFrame(std::to_underlying(Hud::Health1) + twelfth - 1));
    window.draw(hudSprite);
}

void HudRenderingUtility::renderHudReloadTimeAndModules(
    const sf::Vector2f& hudOrigin,
    dgm::Window& window,
    const bool hasTwoWeapons)
{
    const auto& weaponInventory =
        scene.actors.get<WeaponInventory>(scene.playerEntity);
    const auto activeWeapon =
        weaponInventory.weapons[weaponInventory.activeWeapon];

    renderHudReloadTime(hudOrigin, window, hasTwoWeapons);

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

void HudRenderingUtility::renderHudReloadTime(
    const sf::Vector2f& hudOrigin,
    dgm::Window& window,
    const bool hasTwoWeapons)
{
    const auto& weaponInventory =
        scene.actors.get<WeaponInventory>(scene.playerEntity);
    const auto activeWeapon =
        weaponInventory.weapons[weaponInventory.activeWeapon];
    const auto cooldownFactor =
        (activeWeapon.cooldown - activeWeapon.timeTillFire)
        / activeWeapon.cooldown;

    if (hasTwoWeapons)
    {
        auto&& reloadShape = sf::RectangleShape({ cooldownFactor * 52.f, 3.f });
        reloadShape.setFillColor(COLOR_PURPLE);
        reloadShape.setPosition(hudOrigin + sf::Vector2f { 4.f, 21.f });
        window.draw(reloadShape);

        // + inactive one
    }
    else {
        auto&& reloadShape = sf::RectangleShape({ cooldownFactor * 50.f, 3.f });
        reloadShape.setFillColor(COLOR_PURPLE);
        reloadShape.setPosition(hudOrigin + sf::Vector2f { 4.f, 22.f });
        window.draw(reloadShape);
    }
}

void HudRenderingUtility::renderHudReviveIcon(
    const sf::Vector2f& hudOrigin, dgm::Window& window)
{
    if (!scene.playerInventory.emergencyReviveActive) return;

    hudSprite.setTextureRect(reviveIconClip.getFrame(0));
    hudSprite.setPosition({
        hudOrigin.x - reviveIconClip.getFrameSize().x,
        hudOrigin.y,
    });
    window.draw(hudSprite);
}

void HudRenderingUtility::renderHudStrings(dgm::Window& window)
{
    text.setCharacterSize(FONT_BASE_HEIGHT);
#ifdef _DEBUG
    text.setPosition({ 10.f, 2.f });
    text.setString(fpsCounter.getText());
    window.draw(text);
#endif

    if (scene.survivalContext)
    {
        auto& context = scene.survivalContext.value();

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

        text.setString(uni::format("{} $", scene.status.score));
        text.setPosition({ INTERNAL_GAME_RESOLUTION.x
                               - textBounds.getGlobalBounds(text).x - 2.f,
                           30.f });
        window.draw(text);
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

void HudRenderingUtility::renderHudNavigationArrows(dgm::Window& window)
{
    if (!scene.survivalContext) return;
    auto&& context = scene.survivalContext.value();

    // If we are at the start of the wave, skip
    if (context.state != SurvivalModeState::WaitingForEnemiesToDie) return;

    const auto enemyCount = scene.actors.view<EnemyTag>().size();

    if (enemyCount > SHOW_DIRECTIONS_TO_ENEMIES_THRESHOLD) return;
    const auto playerPosition =
        scene.actors.get<Collider>(scene.playerEntity).getPosition();

    for (auto&& [_, collider] : scene.actors.view<EnemyTag, Collider>().each())
    {
        auto direction =
            dgm::Math::toUnit(collider.getPosition() - playerPosition);

        hudSprite.setTextureRect(redArrowClip.getFrame(0));
        hudSprite.setOrigin(sf::Vector2f(redArrowClip.getFrameSize() / 2u));
        hudSprite.setPosition(
            INTERNAL_GAME_RESOLUTION / 2.f + direction * 50.f);
        hudSprite.setRotation(direction.angle());
        window.draw(hudSprite);

        hudSprite.setRotation(sf::degrees(0.f));
        hudSprite.setOrigin({ 0.f, 0.f });
    }
}
