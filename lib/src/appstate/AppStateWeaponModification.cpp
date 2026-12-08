#include "appstate/AppStateWeaponModification.hpp"
#include "appstate/AppStateWeaponModuleSelection.hpp"
#include "appstate/CommonHandler.hpp"
#include "appstate/Game/builders/WeaponBuilder.hpp"
#include "appstate/Game/definitions/Components.hpp"
#include "appstate/Messaging.hpp"
#include "gui/GuiBuilderHelper.hpp"
#include "gui/builders/FormBuilder.hpp"
#include "gui/builders/WidgetBuilder.hpp"
#include "rendering/CameraFactory.hpp"
#include "strings/StringId.hpp"
#include "ui-components/SelectablePanelComponent.hpp"
#include <array>

AppStateWeaponModification::AppStateWeaponModification(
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

void AppStateWeaponModification::input()
{
    CommonHandler::handleInput(app, dic, dic.settings.input);
}

void AppStateWeaponModification::update() {}

void AppStateWeaponModification::draw()
{
    dic.gui.draw();
    dic.virtualCursor.draw();
}

void AppStateWeaponModification::buildLayout()
{
#ifdef ANDROID
    auto&& box = tgui::HorizontalLayout::create({ "90%", "80%" });
#else
    auto&& box = tgui::VerticalLayout::create({ "50%", "80%" });
#endif

    TguiHelper::centerInParent(box);

    auto&& weapon1Panel = buildLoadoutPanel(0);
    auto&& weapon2Panel = buildLoadoutPanel(1);

    box->add(weapon1Panel);
    box->addSpace(0.05f);
    box->add(weapon2Panel);

    dic.gui.rebuildWith(
        dic.guiBuilderFactory.createSimpleLayoutBuilder()
            .withNoBackground()
            .withNoTitle()
            .withContent(box)
            .withNoBottomLeftButton()
            .withBottomRightButton(StringId::Apply, [&] { onResume(); })
            .build());
}

tgui::Container::Ptr
AppStateWeaponModification::buildLoadoutPanel(size_t loadoutIdx)
{
    const bool locked =
        scene.playerInventory.loadout.weapons.size() <= loadoutIdx;

    auto&& panel = tgui::Panel::create();
    panel->getRenderer()->setPadding({ 20.f, 20.f });

    auto&& labelRow = WidgetBuilder::createRow(dic.sizer);
    labelRow->add(WidgetBuilder::createTextLabel(
        dic.strings.getString(
            locked            ? StringId::BoonLocked
            : loadoutIdx == 0 ? StringId::Weapon1Title
                              : StringId::Weapon2Title),
        dic.sizer,
        "justify"_true));
    panel->add(labelRow, "WeaponTitle");

    if (locked) return panel;

    // === clear button ===
    auto&& clearButtonGroup = WidgetBuilder::createRow(dic.sizer);
    panel->add(clearButtonGroup, "ClearButton");

    clearButtonGroup->setPosition({ "0%", "100% - height" });

    clearButtonGroup->add(WidgetBuilder::createRowButton(
        dic.strings.getString(StringId::Clear),
        [this, loadoutIdxCopy = loadoutIdx] { onClearLoadout(loadoutIdxCopy); },
        dic.sizer,
        dic.soundPlayer));

    // === module select buttons ===
    auto&& buttonHbox = tgui::HorizontalLayout::create(
        { "100%", 3 * dic.sizer.getBaseContainerHeight() });
    buttonHbox->setPosition({ "0%", "50% - height / 2" });

    for (auto idx : std::views::iota(0u, 3u))
    {
        const auto module =
            scene.playerInventory.loadout.weapons[loadoutIdx].modules[idx];
        buttonHbox->add(buildButtonForSelectingModule(module, idx, loadoutIdx));
    }

    panel->add(buttonHbox, "ModuleButtonsHbox");

    return panel;
}

tgui::Container::Ptr AppStateWeaponModification::buildButtonForSelectingModule(
    const WeaponModule module, size_t moduleIdx, size_t loadoutIdx)
{
    auto&& wrapper = tgui::Group::create();
    auto&& selectablePanel = SelectablePanelComponent::buildLayout(dic);
    selectablePanel->onClick(
        [this, loadoutIdxCopy = loadoutIdx, moduleIdxCopy = moduleIdx]
        {
            dic.soundPlayer.playClick();
            selectedLoadoutIdx = loadoutIdxCopy;
            selectedModuleIdx = moduleIdxCopy;
            onModSelected();
        });
    selectablePanel->setSize({ "height", "90%" });
    TguiHelper::centerInParent(selectablePanel);

    auto&& image = tgui::Panel::create();
    image->getRenderer()->setTextureBackground(getWeaponModuleTexture(module));
    image->setSize({ "90%", "90%" });
    TguiHelper::centerInParent(image);
    selectablePanel->add(image);

    wrapper->add(selectablePanel);
    return wrapper;
}

void AppStateWeaponModification::onResume()
{
    scene.updatePlayerLoadout();
    restoreGuiViewport();
    app.popState(Messaging::serialize<PopIfNotGame>());
}

void AppStateWeaponModification::onBack()
{
    restoreGuiViewport();
    app.popState();
}

void AppStateWeaponModification::onModSelected()
{
    app.pushState<AppStateWeaponModuleSelection>(
        std::ref(dic),
        std::cref(scene),
        std::ref(selectedModule),
        scene.playerInventory.loadout.weapons[selectedLoadoutIdx]
            .modules[selectedModuleIdx]);
}

void AppStateWeaponModification::onClearLoadout(size_t loadoutIdx)
{
    assert(scene.playerInventory.loadout.weapons.size() > loadoutIdx);
    for (auto& module :
         scene.playerInventory.loadout.weapons[loadoutIdx].modules)
        module = WeaponModule::None;
    dic.soundPlayer.playPovSound(SoundId::UiModUninstall);
    buildLayout();
}

void AppStateWeaponModification::restoreGuiViewport()
{
    dic.gui.getTguiHandle().setAbsoluteViewport(tgui::FloatRect(
        { 0.f, 0.f }, tgui::Vector2f(sf::Vector2f(app.window.getSize()))));
}

void AppStateWeaponModification::restoreFocusImpl(const std::string&)
{
    if (selectedModule)
    {
        scene.playerInventory.loadout.weapons[selectedLoadoutIdx]
            .modules[selectedModuleIdx] = *selectedModule;
        buildLayout();
    }
}
