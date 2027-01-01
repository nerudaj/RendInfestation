#include "appstate/AppStateOptions.hpp"
#include "appstate/AppStateAreYouSure.hpp"
#include "appstate/AppStateInputDetector.hpp"
#include "appstate/CommonHandler.hpp"
#include "filesystem/AppStorage.hpp"
#include "gui/Sizers.hpp"
#include "misc/Compatibility.hpp"
#include "strings/InputKindToStringMapper.hpp"
#include "types/Overloads.hpp"
#include <ranges>

const tgui::Color CONTENT_BGCOLOR = tgui::Color(255, 255, 255, 64);
constexpr const char* TABS_ID = "Options_Tabs";
constexpr const char* OPTIONS_PANEL_ID = "Options_Panel";

std::string resolutionToString(const sf::Vector2u& vec)
{
    return uni::format("  {}x{}", vec.x, vec.y);
}

static std::vector<std::string> getResolutionStrings()
{
    return sf::VideoMode::getFullscreenModes()
           | std::views::transform(
               [](const sf::VideoMode& mode) -> sf::Vector2u
               { return mode.size; })
           | std::views::transform(resolutionToString)
           | uni::ranges::to<std::vector<std::string>>();
}

static std::string intValueFormatter(float val)
{
    return std::to_string(static_cast<int>(val));
}

AppStateOptions::AppStateOptions(
    dgm::App& app,
    DependencyContainer& dic,
    const bool invokedFromGame) noexcept
    : dgm::AppState(app), dic(dic), invokedFromGame(invokedFromGame)
{
    buildLayout();
}

void AppStateOptions::input()
{
    CommonHandler::handleInput(app, dic, dic.settings.input);

    auto tabs = dic.gui.get<tgui::Tabs>(TABS_ID);
    if (dic.input.isMenuCycleLeftPressed())
    {
        tabs->select(
            (tabs->getSelectedIndex() + tabs->getTabsCount() - 1)
            % tabs->getTabsCount());
    }
    else if (dic.input.isMenuCycleRightPressed())
    {
        tabs->select((tabs->getSelectedIndex() + 1) % tabs->getTabsCount());
    }
}

void AppStateOptions::update() {}

void AppStateOptions::draw()
{
    dic.gui.draw();
    dic.virtualCursor.draw();
}

void AppStateOptions::buildLayout()
{
    dic.gui.rebuildWith(
        dic.guiBuilderFactory.createSimpleLayoutBuilder()
            .withNoBackground()
            .withTitleInPanel(
                StringId::Options,
                HeadingLevel::H1,
                tgui::HorizontalAlignment::Left)
            .withContent(dic.guiBuilderFactory.createTabbedLayoutBuilder()
                             .addTab(
                                 StringId::AudioVideoOptionsTab,
                                 [&](tgui::Container::Ptr content)
                                 { onAudioVideoTabSelected(content); })
                             .addTab(
                                 StringId::GameplayOptionsTab,
                                 [&](tgui::Container::Ptr content)
                                 { onInputTabSelected(content); })
                             .addTab(
                                 StringId::BindingsOptionsTab,
                                 [&](tgui::Container::Ptr content)
                                 { onBindingsTabSelected(content); })
                             .setTabSelected(StringId::AudioVideoOptionsTab)
                             .build(TabbedLayoutOptions {
                                 .tabsWidgetId = TABS_ID,
                                 .contentWidgetId = OPTIONS_PANEL_ID,
                                 .contentIsScrollable = true,
                                 .contentClassName = "OptionsPanel",
                             }))
            .withBottomLeftButton(StringId::Back, [&] { onBack(); })
            .withNoBottomRightButton()
            .build());
}

void AppStateOptions::refresh()
{
    buildLayout();
}

void AppStateOptions::onAudioVideoTabSelected(tgui::Container::Ptr content)
{
    const auto FPS_CAP_OPTIONS = std::vector<std::string> {
        "30", "60", "120", dic.strings.getString(StringId::FpsCapUnlimited)
    };
    assert(FPS_CAP_OPTIONS.size() == FPS_CAP_VALUES.size());
    auto&& fpsOptionItr = std::find(
        FPS_CAP_VALUES.begin(),
        FPS_CAP_VALUES.end(),
        dic.settings.video.fpsLimit.get());
    const size_t fpsOptionIdx =
        fpsOptionItr == FPS_CAP_VALUES.end()
            ? 3u // case when somebody tries to hack settings by hand
            : std::distance(FPS_CAP_VALUES.begin(), fpsOptionItr);

    const auto RESOLUTION_OPTIONS = getResolutionStrings();
    auto&& resolutionOptionItr = std::find(
        RESOLUTION_OPTIONS.begin(),
        RESOLUTION_OPTIONS.end(),
        resolutionToString(dic.settings.video.resolution));
    selectedResolutionIdx =
        resolutionOptionItr == RESOLUTION_OPTIONS.end()
            ? 0u
            : std::distance(RESOLUTION_OPTIONS.begin(), resolutionOptionItr);

    content->removeAllWidgets();
    content->add(
        FormBuilder(dic.strings, dic.sizer)
            .addOption(
                StringId::FpsCap,
                WidgetBuilder::createListChoice(
                    FPS_CAP_OPTIONS,
                    fpsOptionIdx,
                    [&, FPS_CAP_OPTIONS = FPS_CAP_OPTIONS](const size_t fpsIdx)
                    {
                        dic.settings.video.fpsLimit =
                            FPS_CAP_VALUES[fpsIdx % FPS_CAP_VALUES.size()];
                    },
                    dic.sizer,
                    dic.soundPlayer))
#ifndef ANDROID
            .addOption(
                StringId::EnableFullscreen,
                WidgetBuilder::createCheckbox(
                    dic.settings.video.fullscreen,
                    [&](const bool val)
                    {
                        dic.settings.video.fullscreen = val;
                        app.window.toggleFullscreen();
                        app.window.getSfmlWindowContext().setMouseCursorVisible(
                            false);
                    }))
            .addOptionWithSubmit(
                StringId::SetResolution,
                WidgetBuilder::createListChoice(
                    RESOLUTION_OPTIONS,
                    selectedResolutionIdx,
                    [&](const size_t idx) { selectedResolutionIdx = idx; },
                    dic.sizer,
                    dic.soundPlayer),
                WidgetBuilder::createRowButton(
                    dic.strings.getString(StringId::Apply),
                    [&]
                    {
                        const auto resolution =
                            sf::VideoMode::getFullscreenModes()
                                [selectedResolutionIdx]
                                    .size;
                        onResolutionSelected(resolution);
                    },
                    dic.sizer,
                    dic.soundPlayer))
#endif
            .addOptionWithSubmit(
                StringId::SetUiScale,
                WidgetBuilder::createSlider(
                    dic.settings.video.uiScale,
                    [&](const float val) { dic.settings.video.uiScale = val; },
                    dic.gui,
                    dic.sizer,
                    SliderProperties {
                        .valueFormatter = [](float val)
                        { return uni::format("{:.1f}", val); },
                        .low = 1.f,
                        .high = 2.f,
                        .step = 0.1f,
                    }),
                WidgetBuilder::createRowButton(
                    dic.strings.getString(StringId::Apply),
                    [&]
                    {
                        dic.sizer.setScale(dic.settings.video.uiScale);
                        refresh();
                    },
                    dic.sizer,
                    dic.soundPlayer))
#ifdef _DEBUG
            .addOption(
                StringId::RenderColliders,
                WidgetBuilder::createCheckbox(
                    dic.settings.video.renderColliders,
                    [&](const bool val)
                    { dic.settings.video.renderColliders = val; }))
            .addOption(
                StringId::SetTheme,
                WidgetBuilder::createDropdown(
                    dic.resmgr.getLoadedResourceIds<tgui::Theme::Ptr>().value(),
                    "",
                    [&](const size_t idx)
                    {
                        dic.gui.setTheme(dic.resmgr.get<tgui::Theme::Ptr>(
                            dic.resmgr.getLoadedResourceIds<tgui::Theme::Ptr>()
                                .value()[idx]));
                        refresh();
                    },
                    dic.sizer))
#endif
            .addSeparator()
            .addOption(
                StringId::MusicVolume,
                WidgetBuilder::createSlider(
                    dic.settings.audio.musicVolume,
                    [&](const float val)
                    { dic.settings.audio.musicVolume = val; },
                    dic.gui,
                    dic.sizer,
                    SliderProperties { .valueFormatter = intValueFormatter,
                                       .low = 0.f,
                                       .high = 100.f,
                                       .step = 1.f }))
            .addOption(
                StringId::SoundVolume,
                WidgetBuilder::createSlider(
                    dic.settings.audio.soundVolume,
                    [&](const float val)
                    { dic.settings.audio.soundVolume = val; },
                    dic.gui,
                    dic.sizer,
                    SliderProperties { .valueFormatter = intValueFormatter,
                                       .low = 0.f,
                                       .high = 100.f,
                                       .step = 1.f }))
            .build());

    updateScrollbarWidth();
}

void AppStateOptions::onInputTabSelected(tgui::Container::Ptr content)
{
    content->removeAllWidgets();
    content->add(
        FormBuilder(dic.strings, dic.sizer)
            .addOption(
                StringId::GamepadDeadzone,
                WidgetBuilder::createSlider(
                    dic.settings.input.gamepadDeadzone,
                    [&](const float val)
                    { dic.settings.input.gamepadDeadzone = val; },
                    dic.gui,
                    dic.sizer,
                    SliderProperties { .valueFormatter = intValueFormatter,
                                       .low = 0.f,
                                       .high = 100.f,
                                       .step = 1.f }))
            .addOption(
                StringId::CursorSpeed,
                WidgetBuilder::createSlider(
                    dic.settings.input.cursorSpeed,
                    [&](const float val)
                    { dic.settings.input.cursorSpeed = val; },
                    dic.gui,
                    dic.sizer,
                    SliderProperties { .valueFormatter = intValueFormatter,
                                       .low = 100.f,
                                       .high = 1000.f,
                                       .step = 10.f }))
            .addOption(
                StringId::CameraFollowsCrosshair,
                WidgetBuilder::createCheckbox(
                    dic.settings.input.cameraFollowsCrosshair,
                    [&](const bool val)
                    { dic.settings.input.cameraFollowsCrosshair = val; }))
            .addSeparator()
            .addOption(
                StringId::ShowTouchControls,
                WidgetBuilder::createCheckbox(
                    dic.settings.input.showTouchControls,
                    [&](const bool val)
                    { dic.settings.input.showTouchControls = val; }))
            .addOption(
                StringId::TouchJoystickOffset,
                WidgetBuilder::createSlider(
                    dic.settings.input.touchJoystickOffset,
                    [&](float newValue)
                    { dic.settings.input.touchJoystickOffset = newValue; },
                    dic.gui,
                    dic.sizer,
                    SliderProperties {
                        .valueFormatter = [](float val)
                        { return uni::format("{:.1f}", val); },
                        .low = 1.f,
                        .high = 2.f,
                        .step = 0.1f,
                    }))
            .addOption(
                StringId::RelativeTouchJoystick,
                WidgetBuilder::createCheckbox(
                    dic.settings.input.relativeTouchJoystick,
                    [&](bool newValue)
                    { dic.settings.input.relativeTouchJoystick = newValue; }))
            .addSeparator()
            .addOption(
                StringId::EraseProgress,
                WidgetBuilder::createButton(
                    dic.strings.getString(StringId::Erase),
                    [&]
                    {
                        app.pushState<AppStateAreYouSure>(
                            dic,
                            StringId::EraseProgressAreYouSure,
                            "popOnConfirm"_true,
                            [&]
                            {
                                dic.saveManager = SaveManager();
                                dic.saveProgress();
                            });
                    },
                    dic.sizer,
                    dic.soundPlayer,
                    WidgetOptions {
                        .enabled = !invokedFromGame,
                    }))
            .build());

    updateScrollbarWidth();
}

template<class V, class T>
bool doesVariantContain(const V& v, T t)
{
    if (std::holds_alternative<T>(v)) return std::get<T>(v) == t;
    return false;
}

void AppStateOptions::onBindingsTabSelected(tgui::Container::Ptr content)
{
    auto&& inputKindMapper = InputKindToStringMapper(dic.strings);
    auto&& hwInputMapper = HwInputToStringMapper();

    auto tableBuilder = TableBuilder(dic.sizer).withHeading({
        dic.strings.getString(StringId::BindingHeadingAction),
        dic.strings.getString(StringId::BindingHeadingKMB),
        dic.strings.getString(StringId::BindingsHeadingGamepad),
    });

    auto buttonOrNothing = [&](tgui::Button::Ptr ptr,
                               bool useNothing) -> tgui::Widget::Ptr
    {
        if (useNothing) return WidgetBuilder::createTextLabel("", dic.sizer);
        return ptr;
    };

    auto addSectionToTable = [&](std::map<InputKind, Binding>& bindings)
    {
        for (auto&& [action, binding] : bindings)
        {
            auto&& [kmbBinding, gamepadBinding] = binding;

            const bool isEscapeKey =
                doesVariantContain(kmbBinding, sf::Keyboard::Key::Escape);
            const bool noKmb =
                doesVariantContain(kmbBinding, std::monostate {});
            const bool noGmp =
                doesVariantContain(gamepadBinding, std::monostate {});

            auto label = WidgetBuilder::createTextLabel(
                inputKindMapper.inputKindToString(action), dic.sizer);
            label->getRenderer()->setPadding({ "5%", "0%", "0%", "0%" });

            tableBuilder.addRow({
                label,
                buttonOrNothing(
                    WidgetBuilder::createRowButton(
                        std::visit(hwInputMapper, kmbBinding),
                        [&]
                        {
                            std::function<void(KmbBinding)> callback =
                                [&](KmbBinding b)
                            { onInputDetected(action, b, bindings); };
                            app.pushState<AppStateInputDetector>(
                                dic, std::move(callback));
                        },
                        dic.sizer,
                        dic.soundPlayer,
                        WidgetOptions { .id =
                                            getBindButtonId<KmbBinding>(action),
                                        .enabled = !isEscapeKey }),
                    noKmb),
                buttonOrNothing(
                    WidgetBuilder::createRowButton(
                        std::visit(hwInputMapper, gamepadBinding),
                        [&]
                        {
                            std::function<void(GamepadBinding)> callback =
                                [&](GamepadBinding b)
                            { onInputDetected(action, b, bindings); };
                            app.pushState<AppStateInputDetector>(
                                dic, std::move(callback));
                        },
                        dic.sizer,
                        dic.soundPlayer,
                        WidgetOptions {
                            .id = getBindButtonId<GamepadBinding>(action),
                        }),
                    noGmp),
            });
        }
    };

    addSectionToTable(dic.settings.bindings.ingameBindings);
    tableBuilder.addSeparator();
    addSectionToTable(dic.settings.bindings.menuBindings);

    content->removeAllWidgets();
    content->add(tableBuilder.build());

    updateScrollbarWidth();
}

void AppStateOptions::updateScrollbarWidth()
{
    // HOTFIX: I need to figure out a better way to property set
    auto&& panel = dic.gui.get<tgui::ScrollablePanel>(OPTIONS_PANEL_ID);

    // is null on the first call because that one happens before the panel
    // is attached to the gui through tabs initial page select
    if (panel)
    {
        panel->getRenderer()->setScrollbarWidth(
            static_cast<float>(dic.sizer.getBaseFontSize()));
    }
}

void AppStateOptions::onBack()
{
    dic.saveSettings();
    app.popState();
}

void AppStateOptions::onResolutionSelected(const sf::Vector2u& resolution)
{
    dic.settings.video.resolution = resolution;
    app.window.changeResolution(resolution);
    dic.gui.setWindow(app.window.getSfmlWindowContext());
    app.window.getSfmlWindowContext().setMouseCursorVisible(false);

    refresh();

    // TODO: Open "Are you sure dialog?"
}
