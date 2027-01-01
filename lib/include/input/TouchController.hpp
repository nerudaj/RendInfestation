#pragma once

#include "gui/Sizers.hpp"
#include <DGM/classes/Collision.hpp>
#include <DGM/classes/Controller.hpp>
#include <DGM/classes/Math.hpp>
#include <DGM/classes/Objects.hpp>
#include <SFML/Window/Event.hpp>
#include <input/InputKind.hpp>
#include <misc/Compatibility.hpp>
#include <optional>

enum class [[nodiscard]] TouchObjectKind
{
    Button,
    Joystick
};

/**
 *  Class representing either touch button or virtual joystick.
 *
 *  This is kind of discriminated union. Both inputs have some area in which
 *  the touch is supposed to be registered.
 *
 *  Joystick "hat" position equals to the touchPosition. Button's touchPosition
 *  is either outside of the touchArea (idle, not pressed) or inside (when the
 * user is actively touching the button, pressing it).
 */
class [[nodiscard]] TouchInput final
{
public:
    TouchInput(
        TouchObjectKind kind, const sf::Vector2f& position, const float radius)
        : touchArea(position, radius), touchPosition(position), kind(kind)
    {
        reset();
    }

    [[nodiscard]] bool readButton() const
    {
        return dgm::Collision::basic(touchArea, sf::Vector2i(touchPosition));
    }

    [[nodiscard]] sf::Vector2f readJoystick(bool relativeMode) const
    {
        if (relativeMode) return dgm::Math::toUnit(touchPosition - touchOrigin);
        return dgm::Math::toUnit(touchPosition - touchArea.getPosition());
    }

    void reset();

public:
    dgm::Circle touchArea;
    sf::Vector2f touchOrigin;
    sf::Vector2f touchPosition;
    TouchObjectKind kind;
};

/**
 * Structure representing a particular layout of touch inputs
 * for your given game. It has a list of touch input objects and
 * some convenience aliases for each of them.
 */
struct [[nodiscard]] TouchModel final
{
public:
    TouchModel(const sf::Vector2u& windowSize, const Sizer& sizer);

public:
    void recomputeLayoutAfterWindowResize(
        const sf::Vector2u& windowSize, const float joyOffset)
    {
        objects = computeLayout(windowSize, joyOffset, sizer);
    }

private:
    static std::array<TouchInput, 5u> computeLayout(
        const sf::Vector2u& windowSize,
        const float joystickOffset,
        const Sizer& sizer);

public:
    const Sizer& sizer;
    std::array<TouchInput, 5u> objects;
    std::map<unsigned, size_t>
        fingerToTouchObject = {}; ///< Each event has finger index associated
                                  ///< with it so we can pair touch begin, touch
                                  ///< moved and touch ended with a single touch
                                  ///< input

    TouchInput& leftJoystick = objects[0];
    TouchInput& rightJoystick = objects[1];
    TouchInput& pauseButton = objects[2];
    TouchInput& swapWeaponButton = objects[3];
    TouchInput& interactButton = objects[4];
};

class [[nodiscard]] TouchController final
{
public:
    explicit TouchController(const sf::Vector2u& windowSize, const Sizer& sizer)
        : model(windowSize, sizer)
    {
    }

public:
    void recomputeLayoutAfterWindowResize(
        const sf::Vector2u& windowSize, const float joyOffset)
    {
        model.recomputeLayoutAfterWindowResize(windowSize, joyOffset);
    }

    void setRelativeJoystickModeEnabled(bool enabled)
    {
        isRelativeJoystickModeEnabled = enabled;
    }

    void processEvent(const std::optional<sf::Event>& e);

    [[nodiscard]] constexpr const TouchModel& getTouchModel() const noexcept
    {
        return model;
    }

    [[nodiscard]] sf::Vector2f getForward() const;

    [[nodiscard]] sf::Vector2f getAimDirection() const;

    [[nodiscard]] bool isBackPressed() const;

    [[nodiscard]] bool isSwitchWeaponsPressed() const;

    [[nodiscard]] bool isInteractPressed() const;

private:
    void processEvent(const sf::Event::TouchBegan& e);

    void processEvent(const sf::Event::TouchEnded& e);

    void processEvent(const sf::Event::TouchMoved& e);

private:
    TouchModel model;
    bool isRelativeJoystickModeEnabled = false;
};
