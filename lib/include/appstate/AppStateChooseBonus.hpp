#pragma once

#include "appstate/Game/definitions/GameScene.hpp"
#include "misc/DependencyContainer.hpp"
#include "settings/AppSettings.hpp"
#include <DGM/dgm.hpp>
#include <utility>

class [[nodiscard]] AppStateChooseBonus final : public dgm::AppState
{
public:
    AppStateChooseBonus(
        dgm::App& app, DependencyContainer& dic, GameScene& scene) noexcept
        : dgm::AppState(
              app,
              dgm::AppStateConfig {
                  .shouldDrawUnderlyingState = true,
              })
        , dic(dic)
        , scene(scene)
        , generatedModules(generatePickerSelection())
    {
        if (!generatedModules.empty()) buildLayout();
    }

public:
    void input() override;
    void update() override;
    void draw() override;

protected:
    void restoreFocusImpl(const std::string& msg) override;

private:
    static tgui::Layout2d getCoreLayoutSize(const size_t numOfBoxes);
    void buildLayout();
    tgui::Container::Ptr createPickerBox(WeaponModule module);
    std::vector<WeaponModule> generatePickerSelection();
    void onSubmit(WeaponModule module);

private:
    DependencyContainer& dic;
    GameScene& scene;
    std::vector<WeaponModule> generatedModules;
};
