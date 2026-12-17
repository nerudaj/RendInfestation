#include "appstate/Game/builders/GameSceneBuilder.hpp"
#include "appstate/Game/builders/ActorBuilder.hpp"
#include "appstate/Game/builders/WeaponBuilder.hpp"
#include "appstate/Game/definitions/WeaponComboCompositions.hpp"
#include "misc/Compatibility.hpp"
#include "rendering/CameraFactory.hpp"
#include <random>

struct [[nodiscard]] ObjectProperties final
{
    bool interactable = false;
    InteractionTriggerType interactType = InteractionTriggerType::Workbench;
    std::optional<int> interactValue = std::nullopt;
};

static ObjectProperties convertObjectProperties(
    const std::vector<tiled::ObjectPropertyModel>& properties)
{
    auto&& result = ObjectProperties {};

    for (auto&& prop : properties)
    {
        if (prop.name == "interactable")
            result.interactable = std::get<bool>(prop.value);
        else if (prop.name == "interactValue")
            result.interactValue = std::get<int>(prop.value);
        else if (prop.name == "interactType")
        {
            const auto typeName = std::get<std::string>(prop.value);
            if (typeName == "workbench")
                result.interactType = InteractionTriggerType::Workbench;
            else if (typeName == "note")
                result.interactType = InteractionTriggerType::Note;
            else if (typeName == "vendor")
                result.interactType = InteractionTriggerType::VendingMachine;
            else
            {
                throw std::runtime_error(
                    "Invalid interact type name: " + typeName);
            }
        }
        else
            throw std::runtime_error("Invalid property name: " + prop.name);
    }

    return result;
}

static inline bool isPassableTile(int id)
{
    return (0 <= id && id <= 2) || (6 <= id && id <= 8)
           || (12 <= id && id <= 14) || id == 18 || id == 19
           || (24 <= id && id <= 27) || id == 30 || (45 <= id && id <= 47)
           || (51 <= id && id <= 63) || id == 69 || id == 75;
}

static inline bool isPassableTileAlt(int id)
{
    return isPassableTile(id) || (31 <= id && id <= 34);
}

static inline bool isAbyssTile(int id)
{
    return 31 <= id && id <= 34;
}

const int TRANSPARENT_TILE_ID = 28;
const int WALL_LIGHT_TILE_ID = 38;
const int WALL_LIGHT_TILE_ID2 = 50;
const int DOOR_TILE_ID = 42;
const int ENEMY_SPAWN_TILE_ID = 43;
const int PLAYER_SPAWN_TILE_ID = 44;

static inline bool shouldDecorTileBeTransparent(int tile)
{
    return tile - 1 == DOOR_TILE_ID || tile - 1 == PLAYER_SPAWN_TILE_ID
           || tile == 0 || tile - 1 == ENEMY_SPAWN_TILE_ID;
}

GameScene GameSceneBuilder::createScene(
    const GameTextureAtlas& atlas,
    const dgm::ResourceManager& resmgr,
    Input& input,
    const GameModeProperties& gameModeProperties,
    const sf::Vector2f& windowResolution,
    const bool goldModulesAvailable)
{
    const auto level = fetchLevel(resmgr, gameModeProperties);

    auto&& tilesClip = atlas.atlas.getClip(atlas.tilesLocation);
    entt::registry actors;

    for (auto&& prop : level.objectLayer.objects)
    {
        const auto propId = prop.gid - tilesClip.getFrameCount() - 1;
        auto&& propEntity =
            ActorBuilder::createProp(actors, { prop.x, prop.y }, propId, atlas);

        const auto properties = convertObjectProperties(prop.properties);
        if (properties.interactable)
            std::ignore = ActorBuilder::createInteractionTrigger(
                actors,
                propEntity,
                properties.interactType,
                properties.interactValue);
    }

    auto artifact = evaluateTileLayers(level, actors, atlas, input);

    // Initialize unlocked modules based on game mode
    if (gameModeProperties.mode == GameMode::Story)
    {
        // TODO: this
    }
    else
    { // Survival
        artifact.unlockedModules = {};
    }

    updateLoadoutWithStartingWeapon(
        artifact, gameModeProperties.boons.startingWeapon);

    if (gameModeProperties.boons.extraWeapon)
    {
        artifact.loadout.weapons.push_back(WeaponConfig {});
    }

    auto&& levelMesh = dgm::Mesh(
        level.meshLayer.data
            | std::views::transform(
                [](int tile)
                {
                    return isPassableTile(tile - 1) ? -(tile - 1)
                           : shouldDecorTileBeTransparent(tile)
                               ? TRANSPARENT_TILE_ID
                               : tile - 1;
                })
            | uni::ranges::to<std::vector>(),
        level.dataSize,
        level.voxelSize);
    auto&& altLevelMesh = dgm::Mesh(
        level.meshLayer.data
            | std::views::transform(
                [](int tile)
                {
                    return isPassableTileAlt(tile - 1)
                               ? isAbyssTile(tile - 1) ? -(tile - 1) : 0
                               : (tile - 1);
                })
            | uni::ranges::to<std::vector>(),
        level.dataSize,
        level.voxelSize);

    auto&& prices = computeInitialVendorPrices(
        artifact.unlockedModules,
        gameModeProperties.boons,
        goldModulesAvailable);

    return GameScene {
        .actors = std::move(actors),
        .playerEntity = artifact.playerEntity,
        .playerEntityLower = artifact.playerEntityLower,
        .navMesh = dgm::WorldNavMesh(levelMesh.clone()),
        .altNavMesh = dgm::WorldNavMesh(altLevelMesh.clone()),
        .levelMesh = std::move(levelMesh),
        .decorationsMesh = dgm::Mesh(
            level.decorLayer.data
                | std::views::transform(
                    [](int tile)
                    {
                        return shouldDecorTileBeTransparent(tile)
                                   ? TRANSPARENT_TILE_ID
                                   : tile - 1;
                    })
                | uni::ranges::to<std::vector>(),
            level.dataSize,
            level.voxelSize),
        .altLevelMesh = std::move(altLevelMesh),
        .levelBounds = dgm::Rect(
            { 0.f, 0.f },
            sf::Vector2f(level.dataSize.componentWiseMul(level.voxelSize))),
        .playerSpawns = std::move(artifact.playerSpawns),
        .enemySpawns = std::move(artifact.enemySpawns),
        .lights = std::move(artifact.lights),
        .survivalContext =
            SurvivalSpawnerContext {
                // starting in WaitingForNextWave, which will increment the
                // wave
                // number
                .wave = (gameModeProperties.boons.wave4start ? 4 : 1) - 1,
            },
        .playerInventory =
            PlayerInventory {
                .loadout = std::move(artifact.loadout),
                .unlockedModules = std::move(artifact.unlockedModules),
                .emergencyReviveActive = gameModeProperties.boons.revive,
            },
        .vendorPrices = std::move(prices),
        .worldCamera = CameraFactory::createFullscreenCamera(
            windowResolution, INTERNAL_GAME_RESOLUTION),
    };
}

GameSceneBuilder::Level GameSceneBuilder::fetchLevel(
    const dgm::ResourceManager& resmgr,
    const GameModeProperties& gameModeProperties)
{
    auto& tiledLevel =
        resmgr.get<tiled::FiniteMapModel>(gameModeProperties.mapName);
    assert(tiledLevel.layers.size() == 3);
    assert(std::holds_alternative<tiled::TileLayerModel>(tiledLevel.layers[0]));
    assert(
        std::holds_alternative<tiled::ObjectGroupModel>(tiledLevel.layers[1]));
    assert(std::holds_alternative<tiled::TileLayerModel>(tiledLevel.layers[2]));
    auto&& layer = std::get<tiled::TileLayerModel>(tiledLevel.layers[0]);
    auto&& decorLayer = std::get<tiled::TileLayerModel>(tiledLevel.layers[2]);

    const auto levelVoxelSize =
        sf::Vector2u { tiledLevel.tilewidth, tiledLevel.tileheight };
    const auto levelDataSize = sf::Vector2u { layer.width, layer.height };

    return Level {
        .meshLayer = layer,
        .objectLayer = std::get<tiled::ObjectGroupModel>(tiledLevel.layers[1]),
        .decorLayer = decorLayer,
        .dataSize = levelDataSize,
        .voxelSize = levelVoxelSize,
    };
}

GameSceneBuilder::LevelCreationArtifact GameSceneBuilder::evaluateTileLayers(
    const Level& level,
    entt::registry& actors,
    const GameTextureAtlas& atlas,
    Input& input)
{
    LevelCreationArtifact result;

    auto tileCoordToWorld = [&](unsigned x, unsigned y)
    {
        return sf::Vector2f {
            x * level.voxelSize.x + level.voxelSize.x / 2.f,
            y * level.voxelSize.y + level.voxelSize.y / 2.f,
        };
    };

    for (unsigned idx = 0, y = 0; y < level.dataSize.y; ++y)
    {
        for (unsigned x = 0; x < level.dataSize.x; ++x, ++idx)
        {
            const int tileValue = level.meshLayer.data[idx] - 1;
            const int decorValue = level.decorLayer.data[idx] - 1;
            if (tileValue == WALL_LIGHT_TILE_ID
                || tileValue == WALL_LIGHT_TILE_ID2)
            {
                const auto position =
                    sf::Vector2u { x, y }.componentWiseMul(level.voxelSize)
                    + sf::Vector2u { 16, 69 };
#ifdef RENDER_LIGHTS
                result.lights.push_back(LightSource {
                    .position = sf::Vector2f { position },
                    .spriteId = 0,
                    .color = COLOR_MUTED_YELLOW,
                });
#endif
            }

            if (decorValue == ENEMY_SPAWN_TILE_ID)
            {
                result.enemySpawns.push_back(tileCoordToWorld(x, y));
            }
            else if (decorValue == PLAYER_SPAWN_TILE_ID)
            {
                result.playerSpawns.push_back(tileCoordToWorld(x, y));
            }
            else if (decorValue == DOOR_TILE_ID)
            {
                const int decorValueRight = level.decorLayer.data[idx + 1] - 1;
                const int decorValueBelow =
                    level.decorLayer.data[idx + level.dataSize.x] - 1;
                if (decorValueRight == DOOR_TILE_ID
                    && decorValueBelow == DOOR_TILE_ID) // door horizontal
                {
                    ActorBuilder::createDoor(
                        actors,
                        sf::Vector2f {
                            sf::Vector2u { x * level.voxelSize.x,
                                           y * level.voxelSize.y + 11 },
                        },
                        atlas);
                }
            }
        }
    }

    if (result.playerSpawns.empty())
    {
        throw std::runtime_error("No player spawns in the level!");
    }

    result.playerEntity = ActorBuilder::createPlayer(
        actors, result.playerSpawns.front(), atlas, input, result.loadout);

    result.playerEntityLower = ActorBuilder::createPlayerLegs(
        actors, result.playerSpawns.front(), atlas);

    return result;
}

void GameSceneBuilder::updateLoadoutWithStartingWeapon(
    GameSceneBuilder::LevelCreationArtifact& artifact,
    const WeaponCombo startingWeapon)
{
    if (startingWeapon == WeaponCombo::None)
    {
        return;
    }
    else if (startingWeapon == WeaponCombo::Random)
    {
        auto&& allModules = ALLOWED_MODULES | std::ranges::to<std::vector>();
        // WeaponModule::None must not be in this list
        assert(
            std::ranges::find(allModules, WeaponModule::None)
            == allModules.end());

        std::shuffle(
            allModules.begin(),
            allModules.end(),
            std::mt19937 { std::random_device {}() });

        artifact.unlockedModules =
            allModules | std::views::take(3) | uni::ranges::to<std::set>();
    }
    else if (startingWeapon == WeaponCombo::Sweeper)
    {
        artifact.unlockedModules = COMBO_SWEEPER | uni::ranges::to<std::set>();
    }
    else if (startingWeapon == WeaponCombo::Landmine)
    {
        artifact.unlockedModules = COMBO_LANDMINE | uni::ranges::to<std::set>();
    }
    else if (startingWeapon == WeaponCombo::Fragshot)
    {
        artifact.unlockedModules = COMBO_FRAGSHOT | uni::ranges::to<std::set>();
    }
    else if (startingWeapon == WeaponCombo::Painless)
    {
        artifact.unlockedModules = COMBO_PAINLESS | uni::ranges::to<std::set>();
    }
    else if (startingWeapon == WeaponCombo::WorstEver)
    {
        artifact.unlockedModules =
            COMBO_WORST_EVER | uni::ranges::to<std::set>();
    }
    else if (startingWeapon == WeaponCombo::Tower)
    {
        artifact.unlockedModules = COMBO_TOWER | uni::ranges::to<std::set>();
    }
    else if (startingWeapon == WeaponCombo::Obliterator)
    {
        artifact.unlockedModules =
            COMBO_OBLITERATOR | uni::ranges::to<std::set>();
    }

    assert(artifact.unlockedModules.size() == 3u);
    std::ranges::copy(
        artifact.unlockedModules,
        artifact.loadout.weapons.front().modules.begin());

    assert(std::none_of(
        artifact.loadout.weapons.front().modules.begin(),
        artifact.loadout.weapons.front().modules.end(),
        [](const WeaponModule module)
        { return module == WeaponModule::None; }));
}

std::map<WeaponModule, VendorPrice>
GameSceneBuilder::computeInitialVendorPrices(
    const std::set<WeaponModule>& unlockedModules,
    const GameBoons& boons,
    const bool goldModulesAvailable)
{
    using enum WeaponModule;

    auto&& result = std::map<WeaponModule, VendorPrice> {
        {
            Heal,
            VendorPrice {
                .currentPrice = 100,
                .demandMultiplier = 2,
            },
        },
        {
            MaxHealthUpgrade,
            VendorPrice {
                .currentPrice = 200,
                .demandMultiplier = 2,
            },
        },
        {
            ExtraGun,
            VendorPrice {
                .currentPrice = boons.extraWeapon ? 0 : 1500,
                .demandMultiplier = 0,
            },
        },
        {
            Revive,
            VendorPrice {
                .currentPrice = 1000,
                .demandMultiplier = 10,
            },
        },
    };

    if (goldModulesAvailable)
    {
        result[ShatteringRicochet] = VendorPrice {
            .currentPrice =
                unlockedModules.contains(ShatteringRicochet) ? 0 : 5000,
            .demandMultiplier = 0,
        };

        result[PulseRounds] = VendorPrice {
            .currentPrice = unlockedModules.contains(PulseRounds) ? 0 : 5000,
            .demandMultiplier = 0,
        };

        result[AutomaticShotgun] = VendorPrice {
            .currentPrice =
                unlockedModules.contains(AutomaticShotgun) ? 0 : 5000,
            .demandMultiplier = 0,
        };
    }

    return result;
}
