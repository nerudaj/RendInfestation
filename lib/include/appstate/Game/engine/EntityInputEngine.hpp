#pragma once

#include "appstate/Game/definitions/GameEvents.hpp"
#include "appstate/Game/definitions/GameScene.hpp"
#include "misc/EventQueue.hpp"

class [[nodiscard]] EntityInputEngine final
{
public:
    EntityInputEngine(
        GameScene& scene, EventQueue<GameEvent>& eventQueue) noexcept
        : scene(scene), eventQueue(eventQueue)
    {
    }

public:
    void update(const dgm::Time& time);

private:
    Weapon& getActiveWeapon(WeaponInventory& inventory) const
    {
        return inventory.weapons[inventory.activeWeapon];
    }

private:
    GameScene& scene;
    EventQueue<GameEvent>& eventQueue;
};
