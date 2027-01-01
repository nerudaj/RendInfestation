#pragma once

#include "appstate/AppStateChooseBonus.hpp"
#include "appstate/Game/Janitor.hpp"
#include "appstate/Game/definitions/GameMode.hpp"
#include "appstate/Game/definitions/GameScene.hpp"
#include "appstate/Game/definitions/GameTextureAtlas.hpp"
#include "appstate/Game/engine/Engines.hpp"
#include "appstate/Game/survival/SurvivalBoonUnlockEvaluator.hpp"
#include "appstate/Game/utility/AudioUtility.hpp"
#include "ecs/SystemExecutor.hpp"
#include "misc/DependencyContainer.hpp"
#include "misc/EventQueue.hpp"
#include "settings/AppSettings.hpp"
#include <DGM/dgm.hpp>
#include <SFML/Audio.hpp>
#include <vector>

static_assert(ecs::SystemType<RenderingEngine>);

class [[nodiscard]] AppStateGame : public dgm::AppState
{
public:
    AppStateGame(
        dgm::App& app,
        DependencyContainer& dic,
        const GameTextureAtlas& atlas,
        GameScene& scene,
        const GameModeProperties& gameProps)
        : dgm::AppState(app)
        , dic(dic)
        , atlas(atlas)
        , scene(scene)
        , audioUtility(scene, dic.soundPlayer)
        , systemExecutor(
              AiEngine(scene),
              CameraEngine(scene, dic.settings.input),
              SurvivalGameDirectorEngine(
                  scene, gameEvents, atlas, gameProps.boons.hardMode),
              EntityInputEngine(scene, gameEvents),
              GameRulesEngine(gameEvents, scene, atlas, audioUtility),
              TriggerUpdateEngine(scene, gameEvents),
              AnimationEngine(scene, gameEvents, atlas),
              PhysicsEngine(scene, gameEvents),
              ParticleEngine(scene),
              LifetimeEngine(scene, gameEvents, atlas),
              EmptyHealthHandlerEngine(scene, gameEvents, audioUtility),
              MessageEngine(scene, dic.strings),
              RenderingEngine(
                  dic.resmgr,
                  scene,
                  atlas,
                  dic.settings,
                  dic.touchController,
                  dic.strings))
        , boonUnlockEvaluator(dic.saveManager)
        , gameProps(gameProps)
    {
        gameEvents.pushEvent<event::WaveEnded>();
        dic.jukebox.changePlaylist(PLAYLIST.gameSongs);
        systemExecutor.setFixedUpdateRate(120);
        systemExecutor.get<AiEngine>().setAttackTicketCount(
            gameProps.boons.hardMode ? HARD_ATTACK_TICKET_COUNT
                                     : EASY_ATTACK_TICKET_COUNT);
    }

    ~AppStateGame()
    {
        dic.jukebox.changePlaylist(PLAYLIST.menuSongs);
    }

public:
    void input() override;

    void update() override;

    void draw() override;

private:
    void restoreFocusImpl(const std::string& msg) override;

private:
    DependencyContainer& dic;
    const GameTextureAtlas& atlas;
    GameScene& scene;
    EventQueue<GameEvent> gameEvents;
    AudioUtility audioUtility;
    ecs::SystemExecutor<
        AiEngine,
        CameraEngine,
        SurvivalGameDirectorEngine,
        EntityInputEngine,
        GameRulesEngine,
        TriggerUpdateEngine,
        AnimationEngine,
        PhysicsEngine,
        ParticleEngine,
        LifetimeEngine,
        EmptyHealthHandlerEngine,
        MessageEngine,
        RenderingEngine>
        systemExecutor;
    Janitor janitor;
    SurvivalBoonUnlockEvaluator boonUnlockEvaluator;
    const GameModeProperties gameProps;
};
