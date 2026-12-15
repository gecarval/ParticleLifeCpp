#include "FlexBox.hpp"

#include <algorithm>

FlexBox::FlexBox(const std::string &title, raylib::Vector2 position,
				 Direction direction, float padding, float gap)
	: UI(raylib::Rectangle(position.x, position.y, 0, 0)), _title(title),
	  _direction(direction), _padding(padding), _gap(gap),
	  _dragOffset(raylib::Vector2::Zero()) {
	layout();
}

bool FlexBox::hasTitle() const noexcept {
	return !_title.empty();
}

float FlexBox::titleHeight() const noexcept {
	return hasTitle() ? _titleHeight : 0.0f;
}

raylib::Rectangle FlexBox::titleBar() const noexcept {
	return raylib::Rectangle(_bounds.x, _bounds.y, _bounds.width,
							 titleHeight());
}

FlexBox &FlexBox::layout() {
	const float startX = _bounds.x + _padding;
	const float startY = _bounds.y + titleHeight() + _padding;
	float		cursorX = startX;
	float		cursorY = startY;
	float		contentWidth = MeasureText(_title.c_str(), _fontSize) + 0.0f;
	float		contentHeight = 0.0f;
	bool		first = true;

	for (const std::unique_ptr<UI> &child : _children) {
		if (!child->isVisible()) continue;
		const raylib::Vector2 size = child->getSize();
		if (_direction == Direction::Column) {
			if (!first) cursorY += _gap;
			child->setPosition(raylib::Vector2(startX, cursorY));
			cursorY += size.y;
			contentWidth = std::max(contentWidth, size.x);
			contentHeight = cursorY - startY;
		} else {
			if (!first) cursorX += _gap;
			child->setPosition(raylib::Vector2(cursorX, startY));
			cursorX += size.x;
			contentWidth = std::max(contentWidth, cursorX - startX);
			contentHeight = std::max(contentHeight, size.y);
		}
		first = false;
	}
	setSize(raylib::Vector2(contentWidth + 2 * _padding,
							titleHeight() + contentHeight + 2 * _padding));
	return *this;
}

FlexBox &FlexBox::add(std::unique_ptr<UI> child) {
	if (child) _children.push_back(std::move(child));
	return layout();
}

bool FlexBox::update(raylib::Vector2 mouse, Focus &focus) {
	if (!_visible) return false;
	if (focus.hasMouse(*this)) return dragTo(mouse, focus);
	if (startedDragging(mouse, focus)) return true;

	bool captured = false;
	for (const std::unique_ptr<UI> &child : _children)
		if (child->update(mouse, focus)) captured = true;
	return captured || contains(mouse);
}

bool FlexBox::startedDragging(raylib::Vector2 mouse, Focus &focus) {
	const bool clickedTitle = hasTitle() &&
							  IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
							  CheckCollisionPointRec(mouse, titleBar());
	if (!clickedTitle || !focus.captureMouse(*this)) return false;
	_dragOffset = mouse - getPosition();
	return true;
}

bool FlexBox::dragTo(raylib::Vector2 mouse, Focus &focus) {
	if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
		focus.releaseMouse(*this);
		return false;
	}
	setPosition(mouse - _dragOffset);
	return true;
}

void FlexBox::draw() const {
	if (!_visible) return;
	if (hasTitle()) drawFrame();
	for (const std::unique_ptr<UI> &child : _children) child->draw();
}

void FlexBox::drawOverlay() const {
	if (!_visible) return;
	for (const std::unique_ptr<UI> &child : _children) child->drawOverlay();
}

void FlexBox::drawFrame() const {
	const raylib::Rectangle bar = titleBar();
	DrawRectangleRec(_bounds, _panelColor);
	DrawRectangleRec(bar, _titleColor);
	DrawRectangleLinesEx(_bounds, 1.0f, _borderColor);
	const int textY = static_cast<int>(bar.y + (bar.height - _fontSize) / 2);
	DrawText(_title.c_str(), static_cast<int>(bar.x + _padding), textY,
			 _fontSize, _textColor);
}

FlexBox &FlexBox::setPosition(raylib::Vector2 position) {
	UI::setPosition(position);
	layout();
	return *this;
}

std::string_view FlexBox::className() const noexcept {
	return "FlexBox";
}
