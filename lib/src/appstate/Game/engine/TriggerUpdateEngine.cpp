#include "appstate/Game/engine/TriggerUpdateEngine.hpp"

void TriggerUpdateEngine::operator()(const event::PlayerInteractedWithTrigger&)
{
    assert(scene.interactionTrigger);
    if (!scene.interactionTrigger) return;

    if (scene.interactionTrigger->type == InteractionTriggerType::Workbench)
    {
        eventQueue.pushEvent<event::WorkbenchOpened>();
    }
    else if (scene.interactionTrigger->type == InteractionTriggerType::Note)
    {
        assert(scene.interactionTrigger->value);
        eventQueue.pushEvent<event::NoteOpened>(
            *(scene.interactionTrigger->value));
    }
    else if (
        scene.interactionTrigger->type
        == InteractionTriggerType::VendingMachine)
    {
        eventQueue.pushEvent<event::VendingMachineOpened>();
    }
    else
        assert(false); // unimplemented trigger
}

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
