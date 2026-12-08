#include "appstate/AppStateVendingMachine.hpp"
#include "appstate/CommonHandler.hpp"
#include "gui/GuiBuilderHelper.hpp"

namespace Ids
{
    constexpr const char* Modal = "Modal";
    constexpr const char* ModalBgr = "ModalBackground";
}; // namespace Ids

AppStateVendingMachine::~AppStateVendingMachine()
{
    auto&& modal = dic.gui.get<tgui::ChildWindow>(Ids::Modal);
    modal->close();
    dic.gui.remove(modal);
    dic.gui.remove(dic.gui.get<tgui::Panel>(Ids::ModalBgr));
}

void AppStateVendingMachine::input()
{
    CommonHandler::handleInput(app, dic, dic.settings.input);
}

void AppStateVendingMachine::update() {}

void AppStateVendingMachine::draw()
{
    dic.gui.draw();
    dic.virtualCursor.draw();
}

void AppStateVendingMachine::buildLayout()
{
    const auto&& options = ModalBuilderOptions {
        .modalSize = { "80%", "80%" },
        .titleBarColor = COLOR_MID_BLUE,
        .bodyScrollable = false,
        .bodyPadding = {},
        .bodyPanelClass = "UntexturedWidget",
        .navbarPanelClass = "BottomCutoutPanel",
    };

    auto&& builder = dic.guiBuilderFactory.createModalBuilder();
    auto&& modal = builder.openModal(StringId::SelectModule, options)
                       .withContent(buildVendorSelectionLayout())
                       .withBottomButton(StringId::Close, [&] { onBack(); })
                       .withBottomButton(StringId::Buy, [&] { onBuy(); })
                       .build();

    auto&& background = GuiBuilderHelper::createSemitransparentBlackPanel();
    dic.gui.add(background, Ids::ModalBgr);
    background->onClick([] {});
    dic.gui.add(modal, Ids::Modal);
}

tgui::Container::Ptr AppStateVendingMachine::buildVendorSelectionLayout()
{
    auto&& scrollList = WidgetBuilder::createContainer<tgui::ScrollablePanel>(
        dic.sizer,
        {
            .className = "AllCornersPanelScrollable",
        });

    auto&& vbox = tgui::GrowVerticalLayout::create();
    scrollList->add(vbox);

    // getModuleListEntryId(module)

    return scrollList;
}

tgui::Container::Ptr AppStateVendingMachine::buildVendorListEntryLayout(
    WeaponModule module,
    int price,
    std::optional<StringId> unavailableBecauseReason)
{
    return WidgetBuilder::createRow(dic.sizer);
}

void AppStateVendingMachine::onBuy()
{
    // TODO: this
}

void AppStateVendingMachine::onBack()
{
    app.popState();
}
