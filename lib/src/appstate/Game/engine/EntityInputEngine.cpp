#include "appstate/Game/engine/EntityInputEngine.hpp"

void EntityInputEngine::update(const dgm::Time& time)
{
    scene.actorWithInputCount = 0;

    for (auto&& [entity, controller, body, lookDirection, weaponInventory] :
         scene.actors
             .view<EntityInput, PhysicsBody, LookDirection, WeaponInventory>()
             .each())
    {
        ++scene.actorWithInputCount;

        auto&& forwardImpulse = controller->getForward();
        if (body.ragdoll) forwardImpulse = sf::Vector2f {};
        body.forward += forwardImpulse * body.maxSpeed;

        if (forwardImpulse.length() == 0.f)
        {
            eventQueue.pushEvent<event::ActorStopped>(entity);
        }
        else
        {
            eventQueue.pushEvent<event::ActorMoved>(entity);
        }

        const auto direction = controller->getAimDirection();
        if (direction.length() > 0.f) lookDirection = LookDirection(direction);

        auto&& weapon = getActiveWeapon(weaponInventory);
        if (controller->isShootPressed()
            && weapon.timeTillFire <= sf::Time::Zero)
        {
            eventQueue.pushEvent<event::ActorStartedAttack>(entity);
        }
        else if (controller->isSwapWeaponsPressed())
        {
            weaponInventory.swapWeapon();
        }
        else if (controller->isInteractPressed() && scene.interactionTrigger)
        {
            if (scene.interactionTrigger->type
                == InteractionTriggerType::Workbench)
            {
                eventQueue.pushEvent<event::WorkbenchOpened>();
            }
            else if (
                scene.interactionTrigger->type == InteractionTriggerType::Note)
            {
                assert(scene.interactionTrigger->value);
                eventQueue.pushEvent<event::NoteOpened>(
                    *(scene.interactionTrigger->value));
            }
            else
                assert(false); // unimplemented trigger
        }

        // Reload all weapons at once
        for (auto&& w : weaponInventory.weapons)
        {
            w.timeTillFire -= time.getElapsed();
            if (w.timeTillFire < sf::Time::Zero)
                w.timeTillFire = sf::Time::Zero;
        }
    }
}
