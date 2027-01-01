#pragma once

#include "appstate/Game/Types.hpp"
#include "appstate/Game/definitions/Components.hpp"
#include "appstate/Game/definitions/Constants.hpp"
#include "appstate/Game/definitions/LightSource.hpp"
#include "appstate/Game/definitions/StatusEffect.hpp"
#include "appstate/Game/definitions/SurvivalSpawnerContext.hpp"
#include "appstate/Game/definitions/WeaponLoadout.hpp"
#include "appstate/Game/enums/WeaponModule.hpp"
#include <DGM/dgm.hpp>
#include <array>
#include <entt/entt.hpp>
#include <queue>
#include <set>
#include <vector>

struct [[nodiscard]] HudMessage final
{
    std::string text;
    std::queue<StringId> queuedMessages;
    sf::Time displayTime = sf::Time::Zero;
};

struct [[nodiscard]] VendorPrice
{
    int currentPrice = 0;
    int demandMultiplier = 0; ///< Each time something is bought, the current
                              ///< price is multiplied with this
};

using Ledger = std::set<StringId>;

struct [[nodiscard]] GameStatus final
{
    bool finished = false;
    int score = 0;
    int moneySpent = 0;
    int enemiesKilled = 0;
    int shotsFired = 0;
    int waveBeaten = 0;
    sf::Time gameDuration = sf::Time::Zero;
    Ledger ledger = {};
};

struct [[nodiscard]] PlayerInventory final
{
    WeaponLoadout loadout;
    std::set<WeaponModule> unlockedModules = {};
    int maxHealth = BASE_PLAYER_HEALTH;
    bool emergencyReviveActive = false;
};

struct [[nodiscard]] GameScene final
{
    GameStatus status = {};
    entt::registry actors;
    entt::entity playerEntity;
    entt::entity playerEntityLower;
    dgm::WorldNavMesh navMesh;
    dgm::WorldNavMesh altNavMesh;
    dgm::Mesh levelMesh;
    dgm::Mesh decorationsMesh;
    dgm::Mesh altLevelMesh;
    dgm::Rect levelBounds;
    std::vector<sf::Vector2f> playerSpawns;
    std::vector<sf::Vector2f> enemySpawns;
    const std::vector<LightSource> lights;
    std::optional<SurvivalSpawnerContext> survivalContext = std::nullopt;
    HudMessage hudMessage = {};
    std::optional<InteractionTriggerInventory> interactionTrigger =
        std::nullopt;
    PlayerInventory playerInventory;
    std::map<WeaponModule, VendorPrice> vendorPrices;

    // Camera
    dgm::Camera worldCamera;
    float currentZoomLevel = 1.f;
    dgm::Rect viewportCollider = dgm::Rect({ 0.f, 0.f }, { 1.f, 1.f });

    // recomputed each frame, used for progressive cooldowns
    std::map<SkinType, unsigned> skinCounts = {};
    size_t actorWithInputCount = 0;

    // AI
    int attackTickets = 4;

    void updatePlayerLoadout();
};
