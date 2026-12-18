#pragma once

#include "appstate/Game/enums/WeaponCombo.hpp"
#include "appstate/Game/enums/WeaponModule.hpp"
#include <array>

constexpr const auto COMBO_SWEEPER = std::array {
    WeaponModule::Push,
    WeaponModule::BigBullet,
    WeaponModule::PassthruAmmo,
};

constexpr const auto COMBO_LANDMINE = std::array {
    WeaponModule::Spikes,
    WeaponModule::ExplosiveAmmo,
    WeaponModule::SpreadBarrel_x2,
};

constexpr const auto COMBO_FRAGSHOT = std::array {
    WeaponModule::Spikes,
    WeaponModule::Splitter,
    WeaponModule::SpreadBarrel_x4,
};

constexpr const auto COMBO_PAINLESS = std::array {
    WeaponModule::CadenceBarrel,
    WeaponModule::Ricochet,
    WeaponModule::SpreadBarrel_x2,
};

constexpr const auto COMBO_WORST_EVER = std::array {
    WeaponModule::Spikes,
    WeaponModule::ExplosiveAmmo,
    WeaponModule::PassthruAmmo,
};

constexpr const auto COMBO_TOWER = std::array {
    WeaponModule::CadenceBarrel,
    WeaponModule::Turret,
    WeaponModule::Freeze,
};

constexpr const auto COMBO_FORCEFIELD = std::array {
    WeaponModule::Spikes,
    WeaponModule::PassthruAmmo,
    WeaponModule::Push,
};

constexpr const auto COMBO_CHAOS = std::array {
    WeaponModule::Ricochet,
    WeaponModule::Splitter,
    WeaponModule::ShatteringRicochet,
};

constexpr const auto COMBO_OBLITERATOR = std::array {
    WeaponModule::AutomaticShotgun,
    WeaponModule::ShatteringRicochet,
    WeaponModule::PulseRounds,
};

class [[nodiscard]] WeaponComboUtility final
{
public:
    static constexpr std::array<WeaponModule, 3u>
    getComboComposition(const WeaponCombo combo)
    {
        switch (combo)
        {
            using enum WeaponCombo;

        case Sweeper:
            return COMBO_SWEEPER;
        case Landmine:
            return COMBO_LANDMINE;
        case Fragshot:
            return COMBO_FRAGSHOT;
        case Painless:
            return COMBO_PAINLESS;
        case WorstEver:
            return COMBO_WORST_EVER;
        case Tower:
            return COMBO_TOWER;
        case Forcefield:
            return COMBO_FORCEFIELD;
        case ChaosGun:
            return COMBO_CHAOS;
        case Obliterator:
            return COMBO_OBLITERATOR;
        default:
            assert(false);
        }

        return {};
    }
};
