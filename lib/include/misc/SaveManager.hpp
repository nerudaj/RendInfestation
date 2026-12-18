#pragma once

#include "appstate/Game/enums/WeaponCombo.hpp"
#include "appstate/Game/enums/WeaponModule.hpp"
#include "misc/Compatibility.hpp"
#include <nlohmann/json.hpp>

enum class [[nodiscard]] UnlockStatus : bool
{
    Ok,
    AlreadyUnlocked
};

class [[nodiscard]] SaveManager final
{
public:
    friend void to_json(nlohmann::json& j, const SaveManager& mgr);

    friend void from_json(const nlohmann::json& j, SaveManager& mgr);

public:
    void updateBestScore(size_t mapIdx, int score);

    [[nodiscard]] constexpr int getBestScore(size_t mapIdx) const noexcept
    {
        if (bestScores.size() <= mapIdx) return 0;
        return bestScores[mapIdx];
    }

    [[nodiscard]] constexpr bool isWave4StartUnlocked() const noexcept
    {
        return wave4startUnlocked;
    }

    [[nodiscard]] constexpr bool isExtraWeaponUnlocked() const noexcept
    {
        return extraWeaponUnlocked;
    }

    [[nodiscard]] constexpr bool isReviveUnlocked() const noexcept
    {
        return reviveUnlocked;
    }

    [[nodiscard]] constexpr bool isHardModeUnlocked() const noexcept
    {
        return hardModeUnlocked;
    }

    constexpr const std::set<WeaponCombo>& getUnlockedCombos() const noexcept
    {
        return unlockedWeaponCombos;
    }

    bool wasComboSeen(const WeaponCombo combo) const noexcept
    {
        return seenUnlockedWeaponCombos.contains(combo);
    }

    bool anyUnseenCombos() const noexcept
    {
        return uni::ranges::any_of(
            unlockedWeaponCombos,
            [&](const WeaponCombo combo)
            { return !seenUnlockedWeaponCombos.contains(combo); });
    }

    [[nodiscard]] constexpr bool
    isNthSurvivalMapUnlocked(size_t mapIdx) const noexcept
    {
        return mapIdx < unlockedSurvivalMapCount;
    }

    [[nodiscard]] bool
    isShopModuleUnlocked(const WeaponModule module) const noexcept
    {
        return unlockedShopModules.contains(module);
    }

    constexpr UnlockStatus tryUnlockWave4Start() noexcept
    {
        return std::exchange(wave4startUnlocked, true)
                   ? UnlockStatus::AlreadyUnlocked
                   : UnlockStatus::Ok;
    }

    constexpr UnlockStatus tryUnlockExtraWeapon() noexcept
    {
        return std::exchange(extraWeaponUnlocked, true)
                   ? UnlockStatus::AlreadyUnlocked
                   : UnlockStatus::Ok;
    }

    constexpr UnlockStatus tryUnlockRevive() noexcept
    {
        return std::exchange(reviveUnlocked, true)
                   ? UnlockStatus::AlreadyUnlocked
                   : UnlockStatus::Ok;
    }

    UnlockStatus tryUnlockWeaponCombo(const WeaponCombo combo)
    {
        if (unlockedWeaponCombos.contains(combo))
            return UnlockStatus::AlreadyUnlocked;
        unlockedWeaponCombos.insert(combo);
        return UnlockStatus::Ok;
    }

    void markUnlockedWeaponComboAsSeen(const WeaponCombo combo)
    {
        assert(unlockedWeaponCombos.contains(combo));
        seenUnlockedWeaponCombos.insert(combo);
    }

    constexpr UnlockStatus tryUnlockHardMode() noexcept
    {
        return std::exchange(hardModeUnlocked, true)
                   ? UnlockStatus::AlreadyUnlocked
                   : UnlockStatus::Ok;
    }

    UnlockStatus tryUnlockSurvivalMap(size_t idx);

    UnlockStatus tryUnlockModuleInShop(const WeaponModule module) noexcept
    {
        if (unlockedShopModules.contains(module))
            return UnlockStatus::AlreadyUnlocked;
        unlockedShopModules.insert(module);
        return UnlockStatus::Ok;
    }

private:
    const static inline int version = 9;
    std::vector<int> bestScores = {};
    bool wave4startUnlocked = false;
    bool extraWeaponUnlocked = false;
    bool reviveUnlocked = false;
    bool hardModeUnlocked = false;
    std::set<WeaponModule> unlockedShopModules = {
        WeaponModule::Heal,
        WeaponModule::MaxHealthUpgrade,
        WeaponModule::ExtraGun,
        WeaponModule::Revive,
    };
    std::set<WeaponCombo> unlockedWeaponCombos = { WeaponCombo::None };
    std::set<WeaponCombo> seenUnlockedWeaponCombos = { WeaponCombo::None };
    size_t unlockedSurvivalMapCount = 1;
};
