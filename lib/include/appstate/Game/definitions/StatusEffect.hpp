#pragma once

#include <SFML/System/Time.hpp>

enum class [[nodiscard]] StatusEffectType
{
    None,
    Invincibility,
    Frost,
};

struct [[nodiscard]] StatusEffectInvincibility final
{
};

struct [[nodiscard]] StatusEffectFrozen final
{
    float oldMaxSpeed = 0.f;
};
