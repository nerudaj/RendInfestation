#pragma once

#include "appstate/Game/definitions/GameScene.hpp"
#include <SFML/System/Vector2.hpp>

class [[nodiscard]] SpawnUtility final
{
public:
    [[nodiscard]] static sf::Vector2f
    pickEnemySpawnPosition(const GameScene& scene);

    [[nodiscard]] static sf::Vector2f
    getIdealPlayerRespawnLocation(const GameScene& scene);
};
