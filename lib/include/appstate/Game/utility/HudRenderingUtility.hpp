#pragma once

#include "appstate/Game/TextBoundsCache.hpp"
#include "appstate/Game/definitions/Constants.hpp"
#include "appstate/Game/definitions/GameScene.hpp"
#include "appstate/Game/definitions/GameTextureAtlas.hpp"
#include "input/TouchController.hpp"
#include "strings/StringId.hpp"
#include "strings/StringProvider.hpp"
#include <DGM/classes/ResourceManager.hpp>
#include <DGM/classes/Window.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/System/Vector2.hpp>

class [[nodiscard]] HudRenderingUtility final
{
public:
    HudRenderingUtility(
        const dgm::ResourceManager& resmgr,
        const GameTextureAtlas& atlas,
        GameScene& scene,
        const StringProvider<StringId>& strings)
    : strings(strings)
    , scene(scene)
    , hudSprite(atlas.atlas.getTexture())
    , hudClip(atlas.atlas.getClip(atlas.hudLocation))
    , modulesClip(atlas.atlas.getClip(atlas.modulesLocation))
    , iconsClip(atlas.atlas.getClip(atlas.iconsLocation))
    , reviveIconClip(atlas.atlas.getClip(atlas.reviveIconLocation))
    , redArrowClip(atlas.atlas.getClip(atlas.redArrowLocation))
    , text(resmgr.get<sf::Font>(FONT_NAME))
    {}

public:
    void renderHud(dgm::Window& window);

    void renderInteractPrompt(dgm::Window& window, const sf::Vector2f& origin);
    
    void renderTouchControls(
        dgm::Window& window,
        const TouchController& touchController,
        const bool renderAllTouchControls);

private:
    void renderHudNavigationArrows(dgm::Window& window);

    void renderHudReviveIcon(
        const sf::Vector2f& hudOrigin,
        dgm::Window& window);

    void renderHudBackgroundAndHealth(
        const sf::Vector2f& hudOrigin,
        dgm::Window& window,
        const bool hasTwoWeapons);

    void renderHudReloadTimeAndModules(
        const sf::Vector2f& hudOrigin,
        dgm::Window& window,
        const bool hasTwoWeapons);

    void renderHudReloadTime(
        const sf::Vector2f& hudOrigin,
        dgm::Window& window,
        const bool hasTwoWeapons);

    void renderHudStrings(dgm::Window& window);

private:
    const StringProvider<StringId>& strings;
    GameScene& scene;
    sf::Sprite hudSprite;
    const dgm::Clip& hudClip;
    const dgm::Clip& modulesClip;
    const dgm::Clip& iconsClip;
    const dgm::Clip& reviveIconClip;
    const dgm::Clip& redArrowClip;
    sf::Text text;
    TextBoundsCache textBounds;
};