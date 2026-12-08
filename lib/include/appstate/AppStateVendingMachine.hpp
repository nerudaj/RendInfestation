#pragma once

#include "appstate/Game/definitions/GameScene.hpp"
#include "misc/DependencyContainer.hpp"
#include "strings/StringId.hpp"
#include <DGM/classes/AppState.hpp>
#include <optional>

class [[nodiscard]] AppStateVendingMachine final : public dgm::AppState
{
public:
    AppStateVendingMachine(
        dgm::App& app, DependencyContainer& dic, GameScene& scene)
        : dgm::AppState(
              app,
              dgm::AppStateConfig {
                  .shouldDrawUnderlyingState = true,
              })
        , dic(dic)
        , scene(scene)
    {
        buildLayout();
    }

    ~AppStateVendingMachine();

public:
    void input() override;

    void update() override;

    void draw() override;

public:
    void buildLayout();

    tgui::Container::Ptr buildVendorSelectionLayout();

    tgui::Container::Ptr buildVendorListEntryLayout(
        WeaponModule module,
        int price,
        std::optional<StringId> unavailableBecauseReason = std::nullopt);

    void onBuy();

    void onBack();

private:
    DependencyContainer& dic;
    GameScene& scene;
};
