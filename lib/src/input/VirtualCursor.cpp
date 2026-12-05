#include "input/VirtualCursor.hpp"

VirtualCursorUpdateResult
VirtualCursor::update(const dgm::Time& time, const float cursorSpeed)
{
    const auto cursorDelta = input.getCursorDelta();
    const auto mousePos = sf::Vector2f(sf::Mouse::getPosition(window));
    if (cursorDelta != sf::Vector2f {})
    {
        position = clampPositionByWindow(
            position + cursorDelta * cursorSpeed * time.getDeltaTime(),
            window.getSize());
        return VirtualCursorUpdateResult::MouseMoveEmulationNeeded;
    }
    else if (mousePos != sf::Vector2f {})
    {
        position = mousePos;
    }

    return VirtualCursorUpdateResult::Ok;
}

void VirtualCursor::draw()
{
    sprite.setPosition(position);
    window.draw(sprite);
}

sf::Vector2f VirtualCursor::clampPositionByWindow(
    const sf::Vector2f& currentPosition, const sf::Vector2u& windowSize)
{
    return sf::Vector2f {
        std::clamp(currentPosition.x, 0.f, static_cast<float>(windowSize.x)),
        std::clamp(currentPosition.y, 0.f, static_cast<float>(windowSize.y))
    };
}
