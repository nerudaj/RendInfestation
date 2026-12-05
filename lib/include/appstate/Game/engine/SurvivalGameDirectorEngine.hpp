#pragma once

#include "appstate/Game/definitions/Components.hpp"
#include "appstate/Game/definitions/GameEvents.hpp"
#include "appstate/Game/definitions/GameScene.hpp"
#include "appstate/Game/definitions/GameTextureAtlas.hpp"
#include "appstate/Game/definitions/SurvivalSpawnerContext.hpp"
#include "ecs/SystemInterface.hpp"
#include "misc/EventQueue.hpp"
#include <SFML/System/Time.hpp>
#include <optional>
#include <utility>

/*
 * NOTE for future me
 *
 * This probably should've been an "engine" or a "system"
 * in ECS terms.
 */
class [[nodiscard]] SurvivalGameDirectorEngine final
{
public:
    SurvivalGameDirectorEngine(
        GameScene& scene,
        EventQueue<GameEvent>& eventQueue,
        const GameTextureAtlas& atlas,
        const bool hardMode);

public:
    void operator()(const event::EnemyNpcKilled&);

    void operator()(const event::SurvivalSpawnerTimerHit& e);

    void operator()(const auto&) {}

public:
    void update(const dgm::Time& time);

private:
    /// <returns>Score for killing the enemy</returns>
    int markKilledEnemy(const SkinType& skin);

    int getScoreForEnemy(const SkinType& skin, const int wave) const;

    SkinType getEnemyToSpawn() const;

    int getEnemyCountForWave(const int wave) const;

    sf::Time getEnemySpawnDelay(const int wave) const;

    void setupWave();

private:
    GameScene& scene;
    EventQueue<GameEvent>& eventQueue;
    const GameTextureAtlas& atlas;
    const bool hardMode = false;
};

static_assert(std::is_move_constructible_v<SurvivalGameDirectorEngine>);
static_assert(ecs::IsUpdateable<SurvivalGameDirectorEngine>);
static_assert(ecs::SystemType<SurvivalGameDirectorEngine>);
