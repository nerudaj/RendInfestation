#pragma once

#include "appstate/Game/enums/WeaponCombo.hpp"
#include <string>

enum class [[nodiscard]] GameMode
{
    Story,
    Survival,
};

struct [[nodiscard]] GameBoons final
{
    bool wave4start = false;
    bool extraWeapon = false;
    bool revive = false;
    bool hardMode = false;
    WeaponCombo startingWeapon = WeaponCombo::None;
};

struct [[nodiscard]] GameModeProperties final
{
    GameMode mode = GameMode::Survival;
    size_t mapIdx = 0;
    std::string mapName = "";
    GameBoons boons = {};
};
