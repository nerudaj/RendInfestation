#include "appstate/AppStateChooseBonus.hpp"
#include "appstate/AppStatePause.hpp"
#include "appstate/CommonHandler.hpp"
#include "appstate/Messaging.hpp"
#include "gui/GuiBuilderHelper.hpp"
#include "ui-components/SelectablePanelComponent.hpp"
#include <misc/Compatibility.hpp>
#include <random>

void AppStateChooseBonus::input()
{
    if (generatedModules.empty()) app.popState();

    if (dic.input.isPauseButtonPressed())
    {
        app.pushState<AppStatePause>(dic, scene);
        // If pause button is the same as back button, we need
        // to release it to prevent pause menu from immediately closing again
        dic.input.forceRelease(InputKind::BackButton);
    }

    CommonHandler::handleInput(
        app,
        dic,
        dic.settings.input,
        {
            .disableGoBack = true,
        });
}

void AppStateChooseBonus::update() {}

void AppStateChooseBonus::draw()
{
    dic.gui.draw();
    dic.virtualCursor.draw();
}

void AppStateChooseBonus::restoreFocusImpl(const std::string& msg)
{
    if (auto message = Messaging::deserialize(msg))
    {
        std::visit(
            overloads {
                [&](PopIfNotMenu&) { app.popState(msg); },
                [&](RestartGame&) { app.popState(msg); },
                [&](PopIfNotGame&) {},
            },
            *message);
    }

    buildLayout();
}

tgui::Layout2d AppStateChooseBonus::getCoreLayoutSize(const size_t numOfBoxes)
{
#ifdef ANDROID
    return { uni::format("30% * {}", numOfBoxes).c_str(), "50%" };
#else
    return { uni::format("30% * {}", numOfBoxes).c_str(), "50%" };
#endif
}

void AppStateChooseBonus::buildLayout()
{
    if (generatedModules.empty())
    {
        dic.gui.removeAllWidgets();
        return;
    }

    auto content =
        tgui::Group::create(getCoreLayoutSize(generatedModules.size()));
    TguiHelper::centerInParent(content);

    auto headingPanel = tgui::Panel::create({ "100%", "10%" });
    content->add(headingPanel);
    headingPanel->add(WidgetBuilder::createTextLabel(
        dic.strings.getString(StringId::ChooseBonus),
        dic.sizer,
        "justify"_true));

    auto&& hbox = tgui::HorizontalLayout::create({ "100%", "85%" });
    TguiHelper::alignInParent(
        hbox, tgui::HorizontalAlignment::Left, tgui::VerticalAlignment::Bottom);
    content->add(hbox);

    auto&& leftBox = SelectablePanelComponent::buildLayout(dic);
    leftBox->add(createPickerBox(generatedModules.front()));
    leftBox->onClick([&, module = generatedModules.front()]
                     { onSubmit(module); });
    hbox->add(leftBox);

    if (generatedModules.size() == 2)
    {
        hbox->addSpace(0.02f);

        auto rightBox = SelectablePanelComponent::buildLayout(dic);
        rightBox->add(createPickerBox(generatedModules[1]));
        rightBox->onClick([&, module = generatedModules[1]]
                          { onSubmit(module); });
        hbox->add(rightBox);
    }

    dic.gui.rebuildWith(content);
}

tgui::Container::Ptr AppStateChooseBonus::createPickerBox(WeaponModule module)
{
    auto content = tgui::Group::create();

    auto imageLayout = tgui::Group::create({ "100%", "30%" });
    imageLayout->setPosition({ "0%", "5%" });
    content->add(imageLayout);

    auto image = tgui::Panel::create({ "height", "100%" });
    TguiHelper::alignInParent(
        image, tgui::HorizontalAlignment::Center, tgui::VerticalAlignment::Top);
    image->getRenderer()->setTextureBackground(dic.resmgr.get<tgui::Texture>(
        uni::format("ModuleIcon-{}", std::to_underlying(module))));
    imageLayout->add(image);

    auto descriptionLayout = tgui::Group::create({ "90%", "45%" });
    descriptionLayout->setPosition({ "5%", "50%" });
    content->add(descriptionLayout);

    auto text = WidgetBuilder::createTextLabel(
        dic.strings.getString(getModuleDescription(module)), dic.sizer);
    text->setVerticalAlignment(tgui::VerticalAlignment::Top);
    descriptionLayout->add(text);

    return content;
}

std::vector<WeaponModule> AppStateChooseBonus::generatePickerSelection()
{
    std::set<WeaponModule> draftPool;

    // Base unlock progression
    draftPool.insert(WeaponModule::SpreadBarrel_x2);
    draftPool.insert(WeaponModule::BigBullet);
    draftPool.insert(WeaponModule::Spikes);
    draftPool.insert(WeaponModule::Ricochet);
    draftPool.insert(WeaponModule::PassthruAmmo);
    draftPool.insert(WeaponModule::Push);
    draftPool.insert(WeaponModule::Freeze);

    auto& unlockedModules = scene.playerInventory.unlockedModules;

    if (unlockedModules.size() >= 3)
    {
        draftPool.insert(WeaponModule::CadenceBarrel);
        draftPool.insert(WeaponModule::SpreadBarrel_x4);
        draftPool.insert(WeaponModule::Splitter);
    }

    if (unlockedModules.size() >= 6)
    {
        draftPool.insert(WeaponModule::ExplosiveAmmo);
        draftPool.insert(WeaponModule::Turret);
    }

    // Out-of-line progression
    if (unlockedModules.contains(WeaponModule::SpreadBarrel_x2))
        draftPool.insert(WeaponModule::SpreadBarrel_x4);

    if (unlockedModules.contains(WeaponModule::Spikes)
        || unlockedModules.contains(WeaponModule::BigBullet))
    {
        draftPool.insert(WeaponModule::ExplosiveAmmo);
    }

    if (unlockedModules.contains(WeaponModule::CadenceBarrel))
    {
        draftPool.insert(WeaponModule::Turret);
    }

    if (unlockedModules.contains(WeaponModule::Spikes)
        || unlockedModules.contains(WeaponModule::Dummy)
        || unlockedModules.contains(WeaponModule::Turret))
    {
        draftPool.insert(WeaponModule::Durable);
    }

    // Clear already unlocked modules
    for (auto&& unlocked : unlockedModules)
    {
        if (draftPool.contains(unlocked))
        {
            draftPool.erase(unlocked);
        }
    }

    auto sortablePool = draftPool | uni::ranges::to<std::vector>();
    std::mt19937 gen { static_cast<unsigned>(rand()) };
    uni::ranges::shuffle(sortablePool, gen);

    if (sortablePool.size() > 2) sortablePool.resize(2);
    return sortablePool;
}

void AppStateChooseBonus::onSubmit(WeaponModule module)
{
    scene.playerInventory.unlockedModules.insert(module);
    if (scene.playerInventory.unlockedModules.size() <= 3)
    {
        for (auto& modInWeapon :
             scene.playerInventory.loadout.weapons.front().modules)
        {
            if (modInWeapon == WeaponModule::None)
            {
                modInWeapon = module;
                break;
            }
        }
    }

    scene.updatePlayerLoadout();
    app.popState();
}
