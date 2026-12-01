#pragma once

#include "types/SemanticTypes.hpp"
#include <nlohmann/json.hpp>

struct [[nodiscard]] InputSettings final
{
    float cursorSpeed = 500_px_per_second;
    float gamepadDeadzone = 10.f;
#ifdef ANDROID
    bool showTouchControls = true;
#else
    bool showTouchControls = false;
#endif
    bool cameraFollowsCrosshair = false;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(
    InputSettings,
    cursorSpeed,
    gamepadDeadzone,
    showTouchControls,
    cameraFollowsCrosshair);
