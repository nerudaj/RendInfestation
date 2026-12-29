#include "appstate/Game/engine/SurvivalGameDirectorEngine.hpp"
#include "appstate/Game/builders/ActorBuilder.hpp"
#include "appstate/Game/utility/SpawnUtility.hpp"
#include <cassert>

SurvivalGameDirectorEngine::SurvivalGameDirectorEngine(
    GameScene& scene,
    EventQueue<GameEvent>& eventQueue,
    const GameTextureAtlas& atlas,
    const bool hardMode)
    : scene(scene), eventQueue(eventQueue), atlas(atlas), hardMode(hardMode)
{
}

void SurvivalGameDirectorEngine::operator()(const event::EnemyNpcKilled& e)
{

    ++scene.status.enemiesKilled;

    assert(scene.survivalContext);
    ++(scene.survivalContext->enemiesKilledInCurrentWave);
    scene.status.score += getScoreForEnemy(e.skin, scene.survivalContext->wave);
}

void SurvivalGameDirectorEngine::operator()(
    const event::SurvivalSpawnerTimerHit& e)
{
    ActorBuilder::createNpc(
        scene.actors,
        SpawnUtility::pickEnemySpawnPosition(scene),
        scene,
        e.typeToSpawn,
        atlas);
}

void SurvivalGameDirectorEngine::update(const dgm::Time& time)
{
    assert(scene.survivalContext);
    auto& context = scene.survivalContext.value();

    assert(context.enemiesInCurrentWave >= context.enemiesSpawnedInCurrentWave);

    if (context.state == SurvivalModeState::WaitingForNextWave)
    {
#ifdef NDEBUG
        const auto enemyCount = scene.actors.view<EnemyTag>().size();
        assert(enemyCount == 0);
#endif
        context.timeTillNextWave -= time.getElapsed();
        if (context.timeTillNextWave <= sf::Time::Zero)
        {
            ++context.wave;
            setupWave();
        }
    }
    else if (context.state == SurvivalModeState::SpawningEnemies)
    {
        context.timeTillNextSpawn -= time.getElapsed();
        if (context.timeTillNextSpawn <= sf::Time::Zero)
        {
            context.timeTillNextSpawn = getEnemySpawnDelay(context.wave);
            ++context.enemiesSpawnedInCurrentWave;
            eventQueue.pushEvent<event::SurvivalSpawnerTimerHit>(
                getEnemyToSpawn());

            if (context.enemiesInCurrentWave
                == context.enemiesSpawnedInCurrentWave)
            {
                context.state = SurvivalModeState::WaitingForEnemiesToDie;
            }
        }
    }
    else if (context.state == SurvivalModeState::WaitingForEnemiesToDie)
    {
        if (context.enemiesKilledInCurrentWave >= context.enemiesInCurrentWave)
        {
            context.state = SurvivalModeState::WaitingForNextWave;
            context.timeTillNextWave = sf::seconds(5.f);
            eventQueue.pushEvent<event::WaveEnded>();
        }
    }
}

int SurvivalGameDirectorEngine::getScoreForEnemy(
    const SkinType& skinType, const int wave) const
{
    auto&& [score, hardModeMultiplier] =
        [](const SkinType& skin) -> std::pair<int, float>
    {
        if (skin == SkinType::Scuttlebug)
            return { 1, 1.1f };
        else if (skin == SkinType::ScuttlebugBlue)
            return { 2, 1.2f };
        else if (skin == SkinType::Bighead)
            return { 4, 1.4f };
        else if (skin == SkinType::Beholder)
            return { 8, 1.6f };
        return { 0, 0.f };
    }(skinType);

    if (hardMode) return static_cast<int>(score * wave * hardModeMultiplier);
    return score * wave;
}

SkinType SurvivalGameDirectorEngine::getEnemyToSpawn() const
{
    assert(scene.survivalContext);
    const auto& context = scene.survivalContext.value();

    return [](int currentWave, int enemiesSpawnedInThisWave) -> SkinType
    {
        if (currentWave == 1)
            return SkinType::Scuttlebug;
        else if (currentWave == 2)
        {
            if (enemiesSpawnedInThisWave % 3 == 0) return SkinType::Bighead;
            return SkinType::Scuttlebug;
        }
        else if (currentWave == 3)
        {
            if (enemiesSpawnedInThisWave % 2 == 0)
                return SkinType::Scuttlebug;
            else if (enemiesSpawnedInThisWave % 4 == 3)
                return SkinType::ScuttlebugBlue;
            return SkinType::Bighead;
        }

        if (enemiesSpawnedInThisWave % 2 == 0)
            return SkinType::Scuttlebug;
        else if (enemiesSpawnedInThisWave % 8 == 1)
            return SkinType::Bighead;
        else if (enemiesSpawnedInThisWave % 8 == 5)
            return SkinType::Beholder;
        return SkinType::ScuttlebugBlue;
    }(context.wave, context.enemiesSpawnedInCurrentWave);
}

int SurvivalGameDirectorEngine::getEnemyCountForWave(const int wave) const
{
    if (hardMode)
    {
        if (wave <= 6)
            return wave * 20;
        else if (wave <= 12)
            return wave * 30;
        return wave * 40;
    }

    else if (wave <= 6)
        return wave * 10;
    else if (wave <= 12)
        return wave * 15;
    return wave * 20;
}

sf::Time SurvivalGameDirectorEngine::getEnemySpawnDelay(const int wave) const
{
    if (hardMode)
    {
        if (wave <= 12) return SPAWNER_SPAWN_DELAY / 2.5f;
        return SPAWNER_SPAWN_DELAY / 3.5f;
    }

    if (wave <= 12)
        return SPAWNER_SPAWN_DELAY;
    else if (wave <= 16)
        return SPAWNER_SPAWN_DELAY / 2.f;
    return SPAWNER_SPAWN_DELAY / 3.f;
}

void SurvivalGameDirectorEngine::setupWave()
{
    assert(scene.survivalContext);
    auto& context = scene.survivalContext.value();

    context.enemiesSpawnedInCurrentWave = 0;
    context.enemiesKilledInCurrentWave = 0;
    context.enemiesInCurrentWave = getEnemyCountForWave(context.wave);
    context.state = SurvivalModeState::SpawningEnemies;
}
