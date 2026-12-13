#include "UI.hpp"

UI::UI(raylib::Rectangle bounds) noexcept : _bounds(bounds), _visible(true) {
}

UI &UI::setPosition(raylib::Vector2 position) {
	_bounds.x = position.x;
	_bounds.y = position.y;
	return *this;
}

UI &UI::setSize(raylib::Vector2 size) noexcept {
	_bounds.width = size.x;
	_bounds.height = size.y;
	return *this;
}

raylib::Rectangle UI::getBounds() const noexcept {
	return _bounds;
}

raylib::Vector2 UI::getPosition() const noexcept {
	return raylib::Vector2(_bounds.x, _bounds.y);
}

raylib::Vector2 UI::getSize() const noexcept {
	return raylib::Vector2(_bounds.width, _bounds.height);
}

bool UI::isTyping() const noexcept {
	return false;
}

bool UI::contains(raylib::Vector2 point) const noexcept {
	return CheckCollisionPointRec(point, _bounds);
}

bool UI::isVisible() const noexcept {
	return _visible;
}

UI &UI::setVisible(bool visible) noexcept {
	_visible = visible;
	return *this;
}

std::string_view UI::className() const noexcept {
	return "UI";
}
