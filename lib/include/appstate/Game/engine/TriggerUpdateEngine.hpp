#pragma once

#include "appstate/Game/definitions/GameEvents.hpp"
#include "appstate/Game/definitions/GameScene.hpp"
#include "misc/EventQueue.hpp"
#include <DGM/classes/Time.hpp>

class [[nodiscard]] TriggerUpdateEngine final
{
public:
    TriggerUpdateEngine(
        GameScene& scene, EventQueue<GameEvent>& eventQueue) noexcept
        : scene(scene), eventQueue(eventQueue)
    {
    }

public:
    void operator()(const event::PlayerInteractedWithTrigger& e);

    void operator()(const auto&) {}

public:
    void update(const dgm::Time& time);

private:
    GameScene& scene;
    EventQueue<GameEvent>& eventQueue;
};
