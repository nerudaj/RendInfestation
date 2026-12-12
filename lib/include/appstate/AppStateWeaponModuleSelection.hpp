#pragma once

#include "appstate/Game/definitions/GameScene.hpp"
#include "misc/DependencyContainer.hpp"
#include "ui-components/WeaponModuleDetailComponent.hpp"
#include <DGM/classes/AppState.hpp>
#include <optional>
#include <ranges>

class [[nodiscard]] AppStateWeaponModuleSelection final : public dgm::AppState
{
public:
    AppStateWeaponModuleSelection(
        dgm::App& app,
        DependencyContainer& dic,
        const GameScene& scene,
        std::optional<WeaponModule>& outModule,
        const WeaponModule currentlySelectedModule);

    ~AppStateWeaponModuleSelection();

public:
    void input() override;

    void update() override;

    void draw() override;

private:
    void buildLayout();

    tgui::Container::Ptr buildModuleSelectionLayout();

    tgui::Container::Ptr buildModuleListEntryLayout(const WeaponModule module);

    std::string getModuleListEntryId(const WeaponModule module) const
    {
        return std::format("ModuleListEntry-{}", std::to_underlying(module));
    }

    void onCancel();

    void onApply();

    void onRemoveMod();

    void onModuleSelected(const WeaponModule newSelectedModule);

private:
    DependencyContainer& dic;
    const GameScene& scene;
    std::optional<WeaponModule>& outModule;
    WeaponModule selectedModule;
    WeaponModuleDetailComponent moduleDetailComponent;
};
