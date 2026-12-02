#include "appstate/Game/survival/SurvivalGameDirector.hpp"

SurvivalGameDirector::SurvivalGameDirector(
    int startingWave, const bool hardMode)
    : context(createInitialContext()), hardMode(hardMode)
{
    // starting in WaitingForNextWave, which will increment the wave number
    context.wave = startingWave - 1;
}

void SurvivalGameDirector::update(
    const sf::Time& time, EventQueue<GameEvent>& eventQueue)
{
    if (context.state == SurvivalModeState::WaitingForNextWave)
    {
        context.timeTillNextWave -= time;
        if (context.timeTillNextWave <= sf::Time::Zero)
        {
            ++context.wave;
            setupWave();
        }
    }
    else if (context.state == SurvivalModeState::SpawningEnemies)
    {
        context.timeTillNextSpawn -= time;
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

int SurvivalGameDirector::markKilledEnemy(const Skin& skin)
{
    ++context.enemiesKilledInCurrentWave;
    return getScoreForEnemy(skin);
}

int SurvivalGameDirector::getScoreForEnemy(const Skin& skin) const
{
    auto&& [score, hardModeMultiplier] = [](const Skin& skin) -> std::pair<int, float>
    {
        if (skin.skinType == SkinType::Scuttlebug)
            return {1, 1.1f};
        else if (skin.skinType == SkinType::ScuttlebugBlue)
            return {2, 1.2f};
        else if (skin.skinType == SkinType::Bighead)
            return {4, 1.4f};
        else if (skin.skinType == SkinType::Beholder)
            return {8, 1.6f};
        return {0, 0.f};
    }(skin);

    if (hardMode)
        return static_cast<int>(score * context.wave * hardModeMultiplier);
    return score * context.wave;
}

SurvivalSpawnerContext SurvivalGameDirector::createInitialContext()
{
    return SurvivalSpawnerContext {};
}

SkinType SurvivalGameDirector::getEnemyToSpawn() const
{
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

int SurvivalGameDirector::getEnemyCountForWave(int wave)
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

sf::Time SurvivalGameDirector::getEnemySpawnDelay(int wave)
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

void SurvivalGameDirector::setupWave()
{
    context.enemiesSpawnedInCurrentWave = 0;
    context.enemiesKilledInCurrentWave = 0;
    context.enemiesInCurrentWave = getEnemyCountForWave(context.wave);
    context.state = SurvivalModeState::SpawningEnemies;
}
