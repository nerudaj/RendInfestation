#pragma once

#include "appstate/Game/definitions/GameEvents.hpp"
#include "appstate/Game/definitions/GameScene.hpp"
#include "strings/StringId.hpp"
#include "strings/StringProvider.hpp"

class [[nodiscard]] MessageEngine final
{
public:
    MessageEngine(
        GameScene& scene, const StringProvider<StringId>& strings) noexcept
        : scene(scene), strings(strings)
    {
    }

public:
    void operator()(const event::EmergencyReviveAcquired&);
    void operator()(const event::PlayerRevived&);

    void operator()(const auto&) {}

public:
    void update(const dgm::Time& time);

    void postMessage(StringId messageId, bool updateLedger = true);

private:
    GameScene& scene;
    const StringProvider<StringId>& strings;
};
