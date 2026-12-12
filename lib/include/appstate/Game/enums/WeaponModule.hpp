#pragma once

#include "strings/StringId.hpp"
#include <array>
#include <misc/Compatibility.hpp>
#include <stdexcept>

enum class [[nodiscard]] WeaponModule
{
    None = 0,
    SpreadBarrel_x4,
    SpreadBarrel_x2,
    CadenceBarrel,
    Burster,
    Ricochet,
    PassthruAmmo,
    BigBullet,
    Splitter,
    Homing,
    Durable,
    Spikes,
    Push,
    Dummy,
    ExplosiveAmmo,
    Turret,
    Zap,
    Freeze,
    Vampire,
    Heal,
    ExtraGun,
    Revive,
    MaxHealthUpgrade,
    ShatteringRicochet,
    PulseRounds,
    AutomaticShotgun,
};

constexpr auto ALLOWED_MODULES = std::array {
    // WeaponModule::None should not be part of this list
    WeaponModule::SpreadBarrel_x2, WeaponModule::SpreadBarrel_x4,
    WeaponModule::CadenceBarrel,   WeaponModule::ExplosiveAmmo,
    WeaponModule::Ricochet,        WeaponModule::PassthruAmmo,
    WeaponModule::BigBullet,       WeaponModule::Spikes,
    WeaponModule::Splitter,        WeaponModule::Push,
    WeaponModule::Turret,          WeaponModule::Durable,
    WeaponModule::Freeze,
};

constexpr auto VENDOR_MODULES = std::array {
    WeaponModule::Heal,
    WeaponModule::MaxHealthUpgrade,
    WeaponModule::ExtraGun,
    WeaponModule::Revive,
    WeaponModule::ShatteringRicochet,
    WeaponModule::AutomaticShotgun,
    WeaponModule::PulseRounds,
};

static inline StringId getModuleName(WeaponModule module)
{
    switch (module)
    {
    case WeaponModule::None:
        return StringId::WeaponModule_None;
    case WeaponModule::SpreadBarrel_x4:
        return StringId::WeaponModule_SpreadBarrel;
    case WeaponModule::SpreadBarrel_x2:
        return StringId::WeaponModule_SpreadBarrelx2;
    case WeaponModule::CadenceBarrel:
        return StringId::WeaponModule_CadenceBarrel;
    case WeaponModule::Ricochet:
        return StringId::WeaponModule_Ricochet;
    case WeaponModule::PassthruAmmo:
        return StringId::WeaponModule_PassthruAmmo;
    case WeaponModule::BigBullet:
        return StringId::WeaponModule_BigBullet;
    case WeaponModule::Splitter:
        return StringId::WeaponModule_Splitter;
    case WeaponModule::Durable:
        return StringId::WeaponModule_Durable;
    case WeaponModule::Spikes:
        return StringId::WeaponModule_Spikes;
    case WeaponModule::Push:
        return StringId::WeaponModule_Push;
    case WeaponModule::ExplosiveAmmo:
        return StringId::WeaponModule_ExplosiveAmmo;
    case WeaponModule::Turret:
        return StringId::WeaponModule_Turret;
    case WeaponModule::Zap:
        return StringId::WeaponModule_Zap;
    case WeaponModule::Freeze:
        return StringId::WeaponModule_Freeze;
    case WeaponModule::Heal:
        return StringId::WeaponModule_Heal;
    case WeaponModule::ExtraGun:
        return StringId::WeaponModule_ExtraGun;
    case WeaponModule::Revive:
        return StringId::WeaponModule_Revive;
    case WeaponModule::MaxHealthUpgrade:
        return StringId::WeaponModule_MaxHealthUpgrade;
    case WeaponModule::ShatteringRicochet:
        return StringId::WeaponModule_ShatteringRicochet;
    case WeaponModule::PulseRounds:
        return StringId::WeaponModule_PulseRounds;
    case WeaponModule::AutomaticShotgun:
        return StringId::WeaponModule_AutomaticShotgun;
    }

    throw std::runtime_error(uni::format(
        "getModuleNames: Module {} not handled", std::to_underlying(module)));
}

static inline StringId getModuleDescription(WeaponModule module)
{
    switch (module)
    {
    case WeaponModule::None:
        return StringId::WeaponModuleDesc_None;
    case WeaponModule::SpreadBarrel_x4:
        return StringId::WeaponModuleDesc_SpreadBarrelx4;
    case WeaponModule::SpreadBarrel_x2:
        return StringId::WeaponModuleDesc_SpreadBarrelx2;
    case WeaponModule::CadenceBarrel:
        return StringId::WeaponModuleDesc_CadenceBarrel;
    case WeaponModule::Ricochet:
        return StringId::WeaponModuleDesc_Ricochet;
    case WeaponModule::PassthruAmmo:
        return StringId::WeaponModuleDesc_PassthruAmmo;
    case WeaponModule::BigBullet:
        return StringId::WeaponModuleDesc_BigBullet;
    case WeaponModule::Splitter:
        return StringId::WeaponModuleDesc_Splitter;
    case WeaponModule::Durable:
        return StringId::WeaponModuleDesc_Durable;
    case WeaponModule::Spikes:
        return StringId::WeaponModuleDesc_Spikes;
    case WeaponModule::Push:
        return StringId::WeaponModuleDesc_Push;
    case WeaponModule::ExplosiveAmmo:
        return StringId::WeaponModuleDesc_ExplosiveAmmo;
    case WeaponModule::Turret:
        return StringId::WeaponModuleDesc_Turret;
    case WeaponModule::Zap:
        return StringId::WeaponModuleDesc_Zap;
    case WeaponModule::Freeze:
        return StringId::WeaponModuleDesc_Freeze;
    case WeaponModule::Heal:
        return StringId::WeaponModuleDesc_Heal;
    case WeaponModule::ExtraGun:
        return StringId::WeaponModuleDesc_ExtraGun;
    case WeaponModule::Revive:
        return StringId::WeaponModuleDesc_Revive;
    case WeaponModule::MaxHealthUpgrade:
        return StringId::WeaponModuleDesc_MaxHealthUpgrade;
    case WeaponModule::ShatteringRicochet:
        return StringId::WeaponModuleDesc_ShatteringRicochet;
    case WeaponModule::PulseRounds:
        return StringId::WeaponModuleDesc_PulseRounds;
    case WeaponModule::AutomaticShotgun:
        return StringId::WeaponModuleDesc_AutomaticShotgun;
    }

    throw std::runtime_error(uni::format(
        "getModuleNames: Module {} not handled", std::to_underlying(module)));
}
