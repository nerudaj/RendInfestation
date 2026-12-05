#include "appstate/Game/engine/TriggerUpdateEngine.hpp"

void TriggerUpdateEngine::update(const dgm::Time& time)
{
    scene.interactionTrigger.reset();

    for (auto&& [entity, inventory] :
         scene.actors.view<DelayedOnLeaveTriggerInventory>().each())
    {
        inventory.delay -= time.getElapsed();

        if (inventory.delay <= sf::Time::Zero)
        {
            auto& targetSkin = scene.actors.get<Skin>(inventory.targetEntity);
            if (targetSkin.animation.getStateName()
                == DOOR_OPEN_ANIMATION_STATE)
            {
                targetSkin.animation.setState(
                    DOOR_CLOSING_ANIMATION_STATE, "looping"_false);
                eventQueue.pushEvent<event::DoorStartsClosing>(
                    inventory.targetEntity);
            }
        }
    }
}
