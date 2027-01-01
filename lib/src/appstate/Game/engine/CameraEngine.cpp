#include "appstate/Game/engine/CameraEngine.hpp"

void CameraEngine::lateUpdate(const dgm::Time& time)
{
    scene.worldCamera.update(time);
    lerpCameraPosition(time);
    updateTimers(time.getElapsed());
    updateState();
}

void CameraEngine::lerpCameraPosition(const dgm::Time& time)
{
    const auto offset =
        dgm::Math::toUnit(
            scene.actors.get<LookDirection>(scene.playerEntity).get())
        * (inputSettings.cameraFollowsCrosshair ? 50.f : 0.f);
    const auto newCameraPosition =
        scene.actors.get<Collider>(scene.playerEntity).getPosition() + offset;

    const auto directionToNew = newCameraPosition - cameraPosition;

    cameraPosition +=
        dgm::Math::toUnit(directionToNew)
        * std::clamp(directionToNew.length(), 0.f, 512.f * time.getDeltaTime());

    setAbsoluteCameraPosition(cameraPosition);
}

void CameraEngine::updateTimers(const sf::Time& time)
{
    assert(scene.survivalContext);
    const auto& context = scene.survivalContext.value();

    const auto currentEnemyCount = context.enemiesSpawnedInCurrentWave
                                   - context.enemiesKilledInCurrentWave;
    if (currentEnemyCount >= TOO_MANY_ENEMIES_THRESHOLD)
    {
        durationOfTooManyEnemiesConcurrently += time;
        if (durationOfNotEnoughEnemiesConcurrently > sf::Time::Zero)
        {
            durationOfNotEnoughEnemiesConcurrently = sf::Time::Zero;
        }
    }
    else if (currentEnemyCount < ONLY_FEW_ENEMIES_THRESHOLD)
    {
        durationOfNotEnoughEnemiesConcurrently += time;
        if (durationOfTooManyEnemiesConcurrently > sf::Time::Zero)
        {
            durationOfTooManyEnemiesConcurrently = sf::Time::Zero;
        }
    }
}

void CameraEngine::updateState()
{
    auto& camera = scene.worldCamera;

    switch (state)
    {
    case CameraZoomState::Default:
        assert(!camera.isZooming());
        if (durationOfTooManyEnemiesConcurrently >= ZOOM_OUT_TIME_THRESHOLD)
        {
            state = CameraZoomState::ZoomingOut;
            camera.zoomGradually(
                MAX_ZOOM_OUT_FACTOR, ZOOM_DURATION, std::identity {});
        }
        break;

    case CameraZoomState::ZoomingOut:
        if (!camera.isZooming()) state = CameraZoomState::ZoomedOut;
        break;

    case CameraZoomState::ZoomedOut:
        assert(!camera.isZooming());
        if (durationOfNotEnoughEnemiesConcurrently >= ZOOM_IN_TIME_THRESHOLD)
        {
            state = CameraZoomState::ZoomingIn;
            camera.zoomGradually(1.f, ZOOM_DURATION, std::identity {});
        }
        break;

    case CameraZoomState::ZoomingIn:
        if (!camera.isZooming()) state = CameraZoomState::Default;
        break;
    }

    scene.currentZoomLevel = state == CameraZoomState::Default ? 1.f : 2.f;
}

void CameraEngine::setAbsoluteCameraPosition(const sf::Vector2f& position)
{
    scene.worldCamera.setPosition(position);
    scene.viewportCollider.setSize(
        (INTERNAL_GAME_RESOLUTION + sf::Vector2f({ 128.f, 128.f }))
        * scene.currentZoomLevel);
    scene.viewportCollider.setPosition(
        position - scene.viewportCollider.getSize() / 2.f);
}
