#pragma once

#include "input/InputKind.hpp"
#include "types/Binding.hpp"
#include <map>
#include <nlohmann/json.hpp>

struct [[nodiscard]] BindingsSettings final
{
    std::map<InputKind, Binding> ingameBindings = {
        { InputKind::Left,
          Binding {
              sf::Keyboard::Key::A,
              std::pair { sf::Joystick::Axis::X, dgm::AxisHalf::Negative } } },
        { InputKind::Right,
          Binding {
              sf::Keyboard::Key::D,
              std::pair { sf::Joystick::Axis::X, dgm::AxisHalf::Positive } } },
        { InputKind::Up,
          Binding {
              sf::Keyboard::Key::W,
              std::pair { sf::Joystick::Axis::Y, dgm::AxisHalf::Negative } } },
        { InputKind::Down,
          Binding {
              sf::Keyboard::Key::S,
              std::pair { sf::Joystick::Axis::Y, dgm::AxisHalf::Positive } } },
        { InputKind::AimLeft,
          Binding {
              sf::Keyboard::Key::Left,
              std::pair { sf::Joystick::Axis::U, dgm::AxisHalf::Negative } } },
        { InputKind::AimRight,
          Binding {
              sf::Keyboard::Key::Right,
              std::pair { sf::Joystick::Axis::U, dgm::AxisHalf::Positive } } },
        { InputKind::AimUp,
          Binding {
              sf::Keyboard::Key::Up,
              std::pair { sf::Joystick::Axis::V, dgm::AxisHalf::Negative } } },
        { InputKind::AimDown,
          Binding {
              sf::Keyboard::Key::Down,
              std::pair { sf::Joystick::Axis::V, dgm::AxisHalf::Positive } } },
        { InputKind::Shoot,
          Binding {
              sf::Mouse::Button::Left,
              std::pair { sf::Joystick::Axis::Z, dgm::AxisHalf::Negative },
          } },
        { InputKind::SwitchWeapons,
          Binding {
              sf::Mouse::Button::Right,
#ifdef ANDROID // Backbone One-friendly binding
              GamepadButton { 3 },
#else // Steam Deck-friendly binding
              GamepadButton { 2 },
#endif
          } },
        { InputKind::Interact,
          Binding {
              sf::Keyboard::Key::E,
#ifdef ANDROID // Backbone One-friendly binding
              GamepadButton { 1 },
#else // Steam Deck-friendly binding
              GamepadButton { 3 },
#endif
          } },
    };

    std::map<InputKind, Binding> menuBindings = {
        { InputKind::BackButton,
          {
              sf::Keyboard::Key::Escape,
#ifdef ANDROID // Backbone One-friendly binding
              GamepadButton { 2 },
#else // Steam Deck-friendly binding
              GamepadButton { 1 },
#endif
          } },
        { InputKind::ConfirmButton,
          {
              std::monostate {},
              GamepadButton { 0 },
          } },
        { InputKind::PauseButton,
          {
              sf::Keyboard::Key::Escape,
#ifdef ANDROID // Backbone One-friendly binding
              GamepadButton { 6 },
#else // Steam Deck-friendly binding
              GamepadButton { 7 },
#endif
          } },
        { InputKind::CursorUp,
          { std::monostate {},
            std::pair { sf::Joystick::Axis::Y, dgm::AxisHalf::Negative } } },
        { InputKind::CursorDown,
          { std::monostate {},
            std::pair { sf::Joystick::Axis::Y, dgm::AxisHalf::Positive } } },
        { InputKind::CursorLeft,
          { std::monostate {},
            std::pair { sf::Joystick::Axis::X, dgm::AxisHalf::Negative } } },
        { InputKind::CursorRight,
          { std::monostate {},
            std::pair { sf::Joystick::Axis::X, dgm::AxisHalf::Positive } } },
        { InputKind::MenuCycleLeft,
          {
              std::monostate {},
              GamepadButton { 4 },
          } },
        { InputKind::MenuCycleRight,
          {
              std::monostate {},
              GamepadButton { 5 },
          } },
    };
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(
    BindingsSettings, ingameBindings, menuBindings);
