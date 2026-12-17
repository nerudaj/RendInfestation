#pragma once

#include "settings/AudioSettings.hpp"
#include "settings/BindingsSettings.hpp"
#include "settings/InputSettings.hpp"
#include "settings/VideoSettings.hpp"
#include <nlohmann/json.hpp>

struct [[nodiscard]] AppSettings final
{
    AudioSettings audio;
    VideoSettings video;
    InputSettings input;
    BindingsSettings bindings;
};

struct [[nodiscard]] AppSettingsStorageModel final
{
    AudioSettingsStorageModel audio;
    VideoSettingsStorageModel video;
    InputSettingsStorageModel input;
    BindingsSettings bindings;

    AppSettingsStorageModel() = default;

    explicit AppSettingsStorageModel(const AppSettings& settings) noexcept
        : audio({ .soundVolume = settings.audio.soundVolume,
                  .musicVolume = settings.audio.musicVolume })
        , video({
              .resolution = settings.video.resolution,
              .fullscreen = settings.video.fullscreen,
              .uiScale = settings.video.uiScale,
              .renderColliders = settings.video.renderColliders,
              .fpsLimit = settings.video.fpsLimit,
          })
        , input({
              .cursorSpeed = settings.input.cursorSpeed,
              .gamepadDeadzone = settings.input.gamepadDeadzone,
              .cameraFollowsCrosshair = settings.input.cameraFollowsCrosshair,
              .showTouchControls = settings.input.showTouchControls,
              .touchJoystickOffset = settings.input.touchJoystickOffset,
              .relativeTouchJoystick = settings.input.relativeTouchJoystick,
          })
        , bindings(settings.bindings)
    {
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(
    AppSettingsStorageModel, audio, video, input, bindings);
