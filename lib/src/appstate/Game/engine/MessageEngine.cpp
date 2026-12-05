#include "appstate/Game/engine/MessageEngine.hpp"

void MessageEngine::operator()(const event::EmergencyReviveAcquired&)
{
    postMessage(StringId::GotRevive, "updateLedger"_false);
}

void MessageEngine::operator()(const event::PlayerRevived&)
{
    postMessage(StringId::Revived, "updateLedger"_false);
}

void MessageEngine::update(const dgm::Time& time)
{
    if (scene.hudMessage.displayTime > sf::Time::Zero)
        scene.hudMessage.displayTime -= time.getElapsed();
    else if (
        scene.hudMessage.displayTime <= sf::Time::Zero
        && !scene.hudMessage.queuedMessages.empty())
    {
        const auto messageId = scene.hudMessage.queuedMessages.front();
        scene.hudMessage.queuedMessages.pop();
        postMessage(messageId);
    }
}

void MessageEngine::postMessage(StringId messageId, bool updateLedger)
{
    if (updateLedger) scene.status.ledger.insert(messageId);

    // Still displaying previous message
    if (scene.hudMessage.displayTime > sf::Time::Zero)
    {
        scene.hudMessage.queuedMessages.push(messageId);
    }
    else
    {
        scene.hudMessage.text = strings.getString(messageId);
        scene.hudMessage.displayTime = sf::seconds(3.f);
    }
}
