#include "appstate/Game/utility/SpawnUtility.hpp"

sf::Vector2f SpawnUtility::pickEnemySpawnPosition(const GameScene& scene)
{
    const auto playerPos =
        scene.actors.get<Collider>(scene.playerEntity).getPosition();

    auto filtered =
        scene.enemySpawns
        | std::views::filter(
            [&playerPos](const auto& spawn)
            { return (spawn - playerPos).length() > MIN_ENEMY_SPAWN_DISTANCE; })
        | uni::ranges::to<std::vector>();

    if (filtered.empty()) return scene.enemySpawns.front();

    return filtered[rand() % filtered.size()];
}

sf::Vector2f SpawnUtility::getIdealPlayerRespawnLocation(const GameScene& scene)
{
    auto&& minDistanceToEnemy = [&](const sf::Vector2f spawnPos) -> float
    {
        float min = std::numeric_limits<float>::infinity();
        for (auto&& [entity, enemyCollider] :
             scene.actors.view<Collider, EnemyTag>().each())
        {
            const auto distance =
                (enemyCollider.getPosition() - spawnPos).length();
            if (distance < min) min = distance;
        }
        return min;
    };

    auto&& minDistanceToEnemyPerSpawn =
        scene.playerSpawns | std::views::transform(minDistanceToEnemy);
    auto&& maxDistance = std::ranges::max_element(minDistanceToEnemyPerSpawn);
    auto&& spawnIdx =
        std::distance(std::begin(minDistanceToEnemyPerSpawn), maxDistance);

    return scene.playerSpawns[spawnIdx];
}
