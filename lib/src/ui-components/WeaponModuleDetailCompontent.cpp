#include "ui-components/WeaponModuleDetailComponent.hpp"

namespace Ids
{
    constexpr const char* Footer = "Footer";
}

tgui::Container::Ptr WeaponModuleDetailComponent::buildLayout(
    std::optional<std::function<tgui::Container::Ptr(void)>> buildFooterLayout)
{
    auto&& panel = tgui::Panel::create();
    panel->setRenderer(
        tgui::Theme::getDefault()->getRenderer("AllCornersPanel"));
    panel->getRenderer()->setPadding({ 20.f, 20.f });

    if (buildFooterLayout)
    {
        auto&& footer =
            tgui::Group::create({ "100%", dic.sizer.getBaseContainerHeight() });

        TguiHelper::alignInParent(
            footer,
            tgui::HorizontalAlignment::Left,
            tgui::VerticalAlignment::Bottom);

        tgui::Container::Ptr footerContent = (*buildFooterLayout)();
        footer->add(footerContent);
        panel->add(footer, Ids::Footer);
    }

    auto&& nameGroup = WidgetBuilder::createRow(dic.sizer);
    nameGroup->add(
        WidgetBuilder::createTextLabel("", dic.sizer, "justify"_true),
        "WeaponModuleDetailName");

    auto&& imageGroup = tgui::Group::create({ "100%", "40%" });
    imageGroup->setPosition({ "0%", "WeaponModuleDetailNameGroup.height" });
    auto&& imagePanel = tgui::Panel::create({ "height", "80%" });
    TguiHelper::centerInParent(imagePanel);
    imageGroup->add(imagePanel, "WeaponModuleDetailImage");

    auto&& descriptionPanel =
        WidgetBuilder::createContainer<tgui::ScrollablePanel>(
            { "100%",
              "100% - WeaponModuleDetailNameGroup.height - "
              "WeaponModuleDetailImageGroup.height" },
            dic.sizer);
    TguiHelper::alignInParent(
        descriptionPanel,
        tgui::HorizontalAlignment::Left,
        tgui::VerticalAlignment::Bottom);
    descriptionPanel->getRenderer()->setPadding({ 10.f, 10.f });

    auto&& description = WidgetBuilder::createTextLabel("", dic.sizer);
    descriptionPanel->add(description, "WeaponModuleDetailDescription");

    if (buildFooterLayout)
    {
        auto&& contentGroup = tgui::Group::create(
            { "100%", uni::format("100% - {}.height", Ids::Footer).c_str() });
        contentGroup->add(nameGroup, "WeaponModuleDetailNameGroup");
        contentGroup->add(imageGroup, "WeaponModuleDetailImageGroup");
        contentGroup->add(descriptionPanel);
        panel->add(contentGroup);
    }
    else
    {
        panel->add(nameGroup, "WeaponModuleDetailNameGroup");
        panel->add(imageGroup, "WeaponModuleDetailImageGroup");
        panel->add(descriptionPanel);
    }

    return panel;
}

void WeaponModuleDetailComponent::refreshDetail(const WeaponModule module)
{
    auto&& name = dic.gui.get<tgui::Label>("WeaponModuleDetailName");
    name->setText(dic.strings.getString(getModuleName(module)));

    auto&& image = dic.gui.get<tgui::Panel>("WeaponModuleDetailImage");
    image->getRenderer()->setTextureBackground(getWeaponModuleTexture(module));

    auto&& description =
        dic.gui.get<tgui::Label>("WeaponModuleDetailDescription");
    description->setText(dic.strings.getString(getModuleDescription(module)));
}
