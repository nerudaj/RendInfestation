#pragma once

#include "appstate/Game/definitions/Components.hpp"
#include "appstate/Game/definitions/GameEvents.hpp"
#include "appstate/Game/definitions/GameScene.hpp"
#include "appstate/Game/definitions/SurvivalSpawnerContext.hpp"
#include "misc/EventQueue.hpp"
#include <SFML/System/Time.hpp>
#include <optional>

/*
 * NOTE for future me
 *
 * This probably should've been an "engine" or a "system"
 * in ECS terms.
 */
class [[nodiscard]] SurvivalGameDirectorEngine final
{
public:
    explicit SurvivalGameDirectorEngine(GameScene& scene, const bool hardMode);

public:
    void operator()(const event::EnemyNpcKilled&);

    void operator()(const auto&) {}

public:
    void update(const sf::Time& time, EventQueue<GameEvent>& eventQueue);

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
    const bool hardMode = false;
};
