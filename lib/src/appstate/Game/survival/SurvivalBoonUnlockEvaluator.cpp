#include "appstate/Game/survival/SurvivalBoonUnlockEvaluator.hpp"
#include "appstate/Game/definitions/WeaponComboCompositions.hpp"
#include <array>

SurvivalBoonUnlockEvaluator::SurvivalBoonUnlockEvaluator(
    SaveManager& saves) noexcept
    : saves(saves)
{
}

void SurvivalBoonUnlockEvaluator::evaluateUnlocks(
    const int beatenWaveNum,
    const size_t mapIdx,
    const PlayerInventory& playerInventory,
    std::function<void(StringId)>&& postMessage)
{
    if (playerInventory.loadout.weapons.size() == 2
        && saves.tryUnlockExtraWeapon() == UnlockStatus::Ok)
    {
        postMessage(StringId::ExtraWeaponUnlocked);
    }

    if (beatenWaveNum == 4 && saves.tryUnlockWave4Start() == UnlockStatus::Ok)
    {
        postMessage(StringId::Wave4SkipUnlocked);
    }

    if (beatenWaveNum == 12 && mapIdx < (MAP_LIMIT - 1)
        && saves.tryUnlockSurvivalMap(mapIdx + 1) == UnlockStatus::Ok)
    {
        postMessage(StringId::NewMapUnlocked);
    }

    if (beatenWaveNum == 12 && mapIdx == 3
        && saves.tryUnlockHardMode() == UnlockStatus::Ok)
    {
        postMessage(StringId::HardModeUnlocked);
    }

    const bool allLoadoutSlotsUsed = std::ranges::any_of(
        playerInventory.loadout.weapons,
        [](const WeaponConfig& weapon)
        {
            // true if all slots are used
            return std::find(
                       weapon.modules.begin(),
                       weapon.modules.end(),
                       WeaponModule::None)
                   == weapon.modules.end();
        });

    if (allLoadoutSlotsUsed
        && saves.tryUnlockWeaponCombo(WeaponCombo::Random) == UnlockStatus::Ok)
    {
        postMessage(StringId::NewWeaponComboUnlocked);
    }

    auto&& hasCombo =
        [&playerInventory](const std::array<WeaponModule, 3u>& combo)
    {
        const auto comboSet = combo | std::ranges::to<std::set>();

        return std::any_of(
            playerInventory.loadout.weapons.begin(),
            playerInventory.loadout.weapons.end(),
            [&comboSet](const WeaponConfig& config)
            {
                return std::all_of(
                    config.modules.begin(),
                    config.modules.end(),
                    [&comboSet](const WeaponModule& module)
                    { return comboSet.contains(module); });
            });
    };

    for (auto&& combo : {
             WeaponCombo::Sweeper,
             WeaponCombo::Landmine,
             WeaponCombo::Fragshot,
             WeaponCombo::Painless,
             WeaponCombo::WorstEver,
             WeaponCombo::Tower,
             WeaponCombo::Forcefield,
             WeaponCombo::Obliterator,
         })
    {
        if (hasCombo(WeaponComboUtility::getComboComposition(combo))
            && saves.tryUnlockWeaponCombo(combo) == UnlockStatus::Ok)
        {
            postMessage(StringId::NewWeaponComboUnlocked);
        }
    }

    if (playerInventory.emergencyReviveActive
        && saves.tryUnlockRevive() == UnlockStatus::Ok)
    {
        postMessage(StringId::StartingEmergencyReviveUnlocked);
    }
}

void SurvivalBoonUnlockEvaluator::evaluatePostGameUnlocks(
    const int beatenWaveNum,
    const size_t mapIdx,
    std::function<void(StringId)>&& postMessage)
{
    // Unlock shop modules
    const auto modules = { WeaponModule::PulseRounds,
                           WeaponModule::ShatteringRicochet,
                           WeaponModule::AutomaticShotgun };
    for (auto&& [idx, module] : uni::views::enumerate(modules))
    {
        if (mapIdx == static_cast<size_t>(idx) && beatenWaveNum >= 10
            && saves.tryUnlockModuleInShop(module) == UnlockStatus::Ok)
        {
            postMessage(StringId::ShopsHaveNewStuff);
        }
    }
}
