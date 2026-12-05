#pragma once

#include "appstate/Game/definitions/GameScene.hpp"
#include "appstate/Game/enums/CameraZoomState.hpp"
#include "settings/InputSettings.hpp"
#include <DGM/classes/Time.hpp>

class [[nodiscard]] CameraEngine final
{
public:
    CameraEngine(GameScene& scene, const InputSettings& inputSettings) noexcept
        : scene(scene), inputSettings(inputSettings)
    {
        cameraPosition =
            scene.actors.get<Collider>(scene.playerEntity).getPosition();
        setAbsoluteCameraPosition(cameraPosition);
    }

public:
    void lateUpdate(const dgm::Time& time);

private:
    void lerpCameraPosition(const dgm::Time& time);

    void updateTimers(const sf::Time& time);

    void updateState();

    void setAbsoluteCameraPosition(const sf::Vector2f& position);

private:
    GameScene& scene;
    const InputSettings& inputSettings;
    sf::Vector2f cameraPosition = { 0.f, 0.f };
    sf::Time durationOfTooManyEnemiesConcurrently = sf::Time::Zero;
    sf::Time durationOfNotEnoughEnemiesConcurrently = sf::Time::Zero;
    CameraZoomState state = CameraZoomState::Default;
};
