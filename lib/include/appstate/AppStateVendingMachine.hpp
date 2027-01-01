#pragma once

#include "appstate/Game/definitions/GameScene.hpp"
#include "misc/DependencyContainer.hpp"
#include "strings/StringId.hpp"
#include "ui-components/WeaponModuleDetailComponent.hpp"
#include <DGM/classes/AppState.hpp>
#include <optional>

class [[nodiscard]] AppStateVendingMachine final : public dgm::AppState
{
public:
    AppStateVendingMachine(
        dgm::App& app, DependencyContainer& dic, GameScene& scene);

    ~AppStateVendingMachine();

public:
    void input() override;

    void update() override;

    void draw() override;

public:
    void buildLayout();

    void rebuildLayout();

    void closeModal();

    tgui::Container::Ptr buildModalLayout();

    tgui::Container::Ptr buildVendorSelectionLayout();

    tgui::Container::Ptr buildVendorListEntryLayout(
        WeaponModule module,
        std::optional<StringId> unavailableBecauseReason = std::nullopt);

    tgui::Container::Ptr buildBuyFooter();

    std::optional<StringId> getLockReason(const WeaponModule module);

    void onItemSelected(WeaponModule item);

    void onBuy();

    void gain(const WeaponModule boughtModule);

    void onBack();

    static std::string getModuleListEntryId(const WeaponModule module)
    {
        return std::format("ModuleListEntry-{}", std::to_underlying(module));
    }

private:
    DependencyContainer& dic;
    GameScene& scene;
    WeaponModule selectedModule = WeaponModule::None;
    WeaponModuleDetailComponent moduleDetailComponent;
};
