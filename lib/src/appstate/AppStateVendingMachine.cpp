#include "appstate/AppStateVendingMachine.hpp"
#include "appstate/CommonHandler.hpp"
#include "appstate/Game/utility/QueryUtility.hpp"
#include "gui/GuiBuilderHelper.hpp"
#include "gui/TguiHelper.hpp"

namespace Ids
{
    constexpr const char* Modal = "Modal";
    constexpr const char* ModalBgr = "ModalBackground";
    constexpr const char* PriceLabel = "PriceLabel";
    constexpr const char* BuyButton = "BuyButton";
    constexpr const char* ModuleIcon = "ModuleIcon";
    constexpr const char* MoneyDisplay = "MoneyLabel";
}; // namespace Ids

AppStateVendingMachine::AppStateVendingMachine(
    dgm::App& app, DependencyContainer& dic, GameScene& scene)
    : dgm::AppState(
          app,
          dgm::AppStateConfig {
              .shouldDrawUnderlyingState = true,
          })
    , dic(dic)
    , scene(scene)
    , moduleDetailComponent(
          dic,
          [&](const WeaponModule module)
          { return QueryUtility::getWeaponModuleTexture(module, dic); })
{
    buildLayout();
}

AppStateVendingMachine::~AppStateVendingMachine()
{
    closeModal();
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
    dic.gui.removeAllWidgets();

    const auto&& options = ModalBuilderOptions {
        .modalSize = { "80%", "80%" },
        .titleBarColor = COLOR_MID_BLUE,
        .bodyScrollable = false,
        .bodyPadding = {},
        .bodyPanelClass = "UntexturedWidget",
        .navbarPanelClass = "BottomCutoutPanel",
        .bottomButtonsAlignment = tgui::HorizontalAlignment::Left,
    };

    auto&& builder = dic.guiBuilderFactory.createModalBuilder();
    auto&& modal = builder.openModal(StringId::VendingTitle, options)
                       .withContent(buildModalLayout())
                       .withBottomButton(StringId::Close, [&] { onBack(); })
                       .build();

    auto&& background = GuiBuilderHelper::createSemitransparentBlackPanel();
    dic.gui.add(background, Ids::ModalBgr);
    background->onClick([] {});
    dic.gui.add(modal, Ids::Modal);
}

void AppStateVendingMachine::rebuildLayout()
{
    closeModal();
    buildLayout();
    onItemSelected(selectedModule);
}

void AppStateVendingMachine::closeModal()
{
    auto&& modal = dic.gui.get<tgui::ChildWindow>(Ids::Modal);
    modal->close();
    dic.gui.remove(modal);
    dic.gui.remove(dic.gui.get<tgui::Panel>(Ids::ModalBgr));
}

tgui::Container::Ptr AppStateVendingMachine::buildModalLayout()
{
    auto&& hbox = tgui::HorizontalLayout::create();

    hbox->add(buildVendorSelectionLayout(), 2.f);
    hbox->add(
        moduleDetailComponent.buildLayout([&] { return buildBuyFooter(); }),
        1.f);

    return hbox;
}

tgui::Container::Ptr AppStateVendingMachine::buildVendorSelectionLayout()
{
    auto&& group = tgui::Group::create();

    auto&& scrollList = WidgetBuilder::createContainer<tgui::ScrollablePanel>(
        { "100%", uni::format("100% - {}.height", Ids::MoneyDisplay).c_str() },
        dic.sizer,
        {
            .className = "AllCornersPanelScrollable",
        });
    scrollList->getRenderer()->setPadding({ 10.f, 10.f });

    auto&& vbox = tgui::GrowVerticalLayout::create();
    scrollList->add(vbox);

    for (auto&& module : VENDOR_MODULES)
    {
        if (!dic.saveManager.isShopModuleUnlocked(module)) continue;

        assert(scene.vendorPrices.contains(module));

        vbox->add(
            buildVendorListEntryLayout(module, getLockReason(module)),
            getModuleListEntryId(module));
    }

    group->add(scrollList);

    auto&& moneyLabelRow = WidgetBuilder::createContainer<tgui::Panel>(
        { "100%", dic.sizer.getBaseContainerHeight() + 20.f },
        dic.sizer,
        {
            .className = "AllCornersPanel",
        });
    moneyLabelRow->getRenderer()->setPadding({ 10.f, 10.f });
    moneyLabelRow->add(WidgetBuilder::createTextLabel(
        uni::format(
            "{} {} $",
            dic.strings.getString(StringId::Budget),
            scene.status.score),
        dic.sizer));
    TguiHelper::alignInParent(
        moneyLabelRow,
        tgui::HorizontalAlignment::Left,
        tgui::VerticalAlignment::Bottom);
    group->add(moneyLabelRow, Ids::MoneyDisplay);

    return group;
}

tgui::Container::Ptr AppStateVendingMachine::buildVendorListEntryLayout(
    WeaponModule module, std::optional<StringId> unavailableBecauseReason)
{
    auto&& row = WidgetBuilder::createContainer<tgui::Panel>(
        { "100%", dic.sizer.getBaseContainerHeight() },
        dic.sizer,
        {
            .className = "UntexturedWidget",
        });

    if (unavailableBecauseReason) row->getRenderer()->setOpacity(0.5f);

    row->onMouseEnter(
        [this, rowCopy = row, moduleCopy = module]
        {
            if (moduleCopy != selectedModule)
                rowCopy->getRenderer()->setBackgroundColor(COLOR_LIGHT_BLUE);
        });
    row->onMouseLeave(
        [this, rowCopy = row, moduleCopy = module]
        {
            if (moduleCopy != selectedModule)
                rowCopy->getRenderer()->setBackgroundColor(
                    tgui::Color::Transparent);
        });

    row->onClick([this, moduleCopy = module] { onItemSelected(moduleCopy); });

    const auto&& iconId =
        std::format("{}{}", Ids::ModuleIcon, std::to_underlying(module));

    row->add(
        [&]
        {
            auto&& iconGroup = tgui::Group::create({ "height", "100%" });

            auto&& panel = tgui::Panel::create({ "90%", "90%" });
            TguiHelper::centerInParent(panel);
            panel->getRenderer()->setTextureBackground(
                QueryUtility::getWeaponModuleTexture(module, dic));
            iconGroup->add(panel);

            return iconGroup;
        }(),
        iconId);

    row->add(
        [&]
        {
            auto&& labelGroup = tgui::Group::create(
                { std::format("100% - {}.width", iconId).c_str(), "100%" });

            TguiHelper::alignInParent(
                labelGroup,
                tgui::HorizontalAlignment::Right,
                tgui::VerticalAlignment::Top);

            auto&& labelText = std::format(
                " {} {}",
                dic.strings.getString(getModuleName(module)),
                unavailableBecauseReason
                    ? dic.strings.getString(unavailableBecauseReason.value())
                    : "");

            labelGroup->add(WidgetBuilder::createTextLabel(
                labelText, dic.sizer, "justify"_false));

            return labelGroup;
        }());

    const auto currentPrice = scene.vendorPrices[module].currentPrice;

    if (currentPrice > 0)
    {
        row->add(
            [&]
            {
                auto&& labelGroup = tgui::Group::create(
                    { std::format("100% - {}.width", iconId).c_str(), "100%" });

                TguiHelper::alignInParent(
                    labelGroup,
                    tgui::HorizontalAlignment::Right,
                    tgui::VerticalAlignment::Top);

                auto&& labelText = std::format("{} $", currentPrice);

                auto&& label = WidgetBuilder::createTextLabel(
                    labelText, dic.sizer, "justify"_false);
                label->setHorizontalAlignment(tgui::HorizontalAlignment::Right);

                labelGroup->add(label);

                return labelGroup;
            }());
    }

    return row;
}

tgui::Container::Ptr AppStateVendingMachine::buildBuyFooter()
{
    auto&& footer = tgui::Group::create();

    auto&& priceLabel =
        WidgetBuilder::createTextLabel("", dic.sizer, "justify"_false);
    footer->add(priceLabel, Ids::PriceLabel);

    auto&& buyButton = WidgetBuilder::createRowButton(
        dic.strings.getString(StringId::Buy),
        [&] { onBuy(); },
        dic.sizer,
        dic.soundPlayer,
        WidgetOptions {
            .enabled = false,
        });
    buyButton->setWidth("25%");
    TguiHelper::alignInParent(
        buyButton,
        tgui::HorizontalAlignment::Right,
        tgui::VerticalAlignment::Center);
    footer->add(buyButton, Ids::BuyButton);

    return footer;
}

std::optional<StringId>
AppStateVendingMachine::getLockReason(const WeaponModule targetModule)
{
    switch (targetModule)
    {
        using enum WeaponModule;

    case Heal:
        if (scene.actors.get<Health>(scene.playerEntity).value
            == scene.playerInventory.maxHealth)
        {
            return StringId::AtFull;
        }
        break;
    case MaxHealthUpgrade:
        break;
    case ExtraGun:
        if (scene.playerInventory.loadout.weapons.size() > 1)
        {
            return StringId::SoldOut;
        }
        break;
    case Revive:
        if (scene.playerInventory.emergencyReviveActive)
        {
            return StringId::AlreadyOwned;
        }
        break;
    case ShatteringRicochet:
    case PulseRounds:
    case AutomaticShotgun:
        if (scene.playerInventory.unlockedModules.contains(targetModule))
        {
            return StringId::SoldOut;
        }
        break;

    default:
        assert(false);
    };

    if (scene.vendorPrices.at(targetModule).currentPrice > scene.status.score)
    {
        return StringId::InsufficientFunds;
    }

    return std::nullopt;
}

void AppStateVendingMachine::onItemSelected(WeaponModule item)
{
    if (selectedModule != WeaponModule::None)
    {
        dic.gui.get<tgui::Panel>(getModuleListEntryId(selectedModule))
            ->getRenderer()
            ->setBackgroundColor(tgui::Color::Transparent);
    }

    dic.soundPlayer.playPovSound(SoundId::UiButtonHover);
    dic.gui.get<tgui::Panel>(getModuleListEntryId(item))
        ->getRenderer()
        ->setBackgroundColor(COLOR_MID_BLUE);

    selectedModule = item;
    moduleDetailComponent.refreshDetail(item);

    const auto price = scene.vendorPrices.at(selectedModule).currentPrice;
    dic.gui.get<tgui::Label>(Ids::PriceLabel)
        ->setText(uni::format("{} $", price));

    WidgetBuilder::setButtonEnabled(
        dic.gui.get<tgui::Button>(Ids::BuyButton),
        // unlocked when no lock reason
        !getLockReason(selectedModule));
}

void AppStateVendingMachine::onBuy()
{
    auto& vendorPrice = scene.vendorPrices.at(selectedModule);
    scene.status.score -= vendorPrice.currentPrice;
    scene.status.moneySpent += vendorPrice.currentPrice;
    vendorPrice.currentPrice *= vendorPrice.demandMultiplier;

    dic.soundPlayer.playPovSound(SoundId::UiCashRegister);

    gain(selectedModule);
    rebuildLayout();
}

void AppStateVendingMachine::gain(const WeaponModule boughtModule)
{
    auto& health = scene.actors.get<Health>(scene.playerEntity);

    switch (boughtModule)
    {
        using enum WeaponModule;

    case Heal:
        health.value = scene.playerInventory.maxHealth;
        break;
    case MaxHealthUpgrade:
        scene.playerInventory.maxHealth =
            static_cast<int>(scene.playerInventory.maxHealth * 1.1f);

        health.value = std::clamp(
            health.value
                + static_cast<int>(scene.playerInventory.maxHealth * 0.1f),
            0,
            scene.playerInventory.maxHealth);
        break;
    case ExtraGun:
        scene.playerInventory.loadout.weapons.push_back(WeaponConfig {});
        break;
    case Revive:
        scene.playerInventory.emergencyReviveActive = true;
        break;
    case ShatteringRicochet:
    case PulseRounds:
    case AutomaticShotgun:
        scene.playerInventory.unlockedModules.insert(boughtModule);
        break;

    default:
        assert(false);
    };
}

void AppStateVendingMachine::onBack()
{
    app.popState();
}
