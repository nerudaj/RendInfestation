#pragma once

#include "types/SemanticTypes.hpp"
#include <nlohmann/json.hpp>
#include <types/Observable.hpp>

struct [[nodiscard]] InputSettingsStorageModel final
{
    float cursorSpeed = 750_px_per_second;
    float gamepadDeadzone = 10.f;
    bool cameraFollowsCrosshair = false;
#ifdef ANDROID
    bool showTouchControls = true;
#else
    bool showTouchControls = false;
#endif
    float touchJoystickOffset = 1.5f;
    bool relativeTouchJoystick = true;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(
    InputSettingsStorageModel,
    cursorSpeed,
    gamepadDeadzone,
    cameraFollowsCrosshair,
    showTouchControls,
    touchJoystickOffset,
    relativeTouchJoystick);

struct [[nodiscard]] InputSettings final
{
    float cursorSpeed;
    float gamepadDeadzone;
    bool cameraFollowsCrosshair;
    bool showTouchControls;
    Observable<float> touchJoystickOffset;
    Observable<bool> relativeTouchJoystick;
};
