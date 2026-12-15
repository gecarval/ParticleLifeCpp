#include "Dropdown.hpp"

Dropdown::Dropdown(const std::string			  &label,
				   const std::vector<std::string> &options,
				   const Getter &getSelected, const Setter &onSelect,
				   raylib::Vector2 size)
	: UI(raylib::Rectangle(0, 0, size.x, size.y)), _label(label),
	  _options(options), _getSelected(getSelected), _onSelect(onSelect),
	  _open(false), _hovered(false), _hoveredOption(_none) {
}

raylib::Rectangle Dropdown::box() const noexcept {
	return raylib::Rectangle(_bounds.x, _bounds.y + _labelHeight, _bounds.width,
							 _bounds.height - _labelHeight);
}

raylib::Rectangle Dropdown::listBounds() const noexcept {
	const raylib::Rectangle header = box();
	const float height = _optionHeight * static_cast<float>(_options.size());
	const float below = header.y + header.height;
	const bool	fitsBelow = below + height <= GetScreenHeight();
	return raylib::Rectangle(header.x, fitsBelow ? below : header.y - height,
							 header.width, height);
}

raylib::Rectangle Dropdown::optionBounds(std::size_t index) const noexcept {
	const raylib::Rectangle list = listBounds();
	return raylib::Rectangle(list.x,
							 list.y + _optionHeight * static_cast<float>(index),
							 list.width, _optionHeight);
}

std::size_t Dropdown::optionAt(raylib::Vector2 point) const noexcept {
	const raylib::Rectangle list = listBounds();
	if (!CheckCollisionPointRec(point, list)) return _none;
	const std::size_t index =
		static_cast<std::size_t>((point.y - list.y) / _optionHeight);
	return index < _options.size() ? index : _none;
}

std::size_t Dropdown::getSelected() const {
	return _getSelected ? _getSelected() : 0;
}

bool Dropdown::update(raylib::Vector2 mouse, Focus &focus) {
	if (!_visible) return false;
	_hovered =
		CheckCollisionPointRec(mouse, box()) && focus.isMouseFreeFor(*this);
	_hoveredOption = _open ? optionAt(mouse) : _none;

	if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && (_open || _hovered))
		focus.captureMouse(*this);
	if (focus.hasMouse(*this) && IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
		handleRelease(focus);
	return _open || _hovered || focus.hasMouse(*this);
}

Dropdown &Dropdown::handleRelease(Focus &focus) {
	if (_hoveredOption != _none) {
		if (_onSelect) _onSelect(_hoveredOption);
		_open = false;
	} else {
		_open = _hovered && !_open;
	}
	if (!_open) focus.releaseMouse(*this);
	return *this;
}

const Dropdown &Dropdown::drawText(const std::string	   &text,
								   const raylib::Rectangle &area) const {
	const int textY = static_cast<int>(area.y + (area.height - _fontSize) / 2);
	::DrawText(text.c_str(), static_cast<int>(area.x + 8.0f), textY, _fontSize,
			   _textColor);
	return *this;
}

void Dropdown::draw() const {
	if (!_visible) return;
	::DrawText(_label.c_str(), static_cast<int>(_bounds.x),
			   static_cast<int>(_bounds.y), _fontSize, _textColor);

	const raylib::Rectangle header = box();
	DrawRectangleRec(header, _hovered || _open ? _hoverColor : _idleColor);
	DrawRectangleLinesEx(header, 1.0f, _borderColor);
	const std::size_t selected = getSelected();
	if (selected < _options.size()) drawText(_options[selected], header);

	const char *arrow = _open ? "^" : "v";
	const int	arrowX = static_cast<int>(header.x + header.width) -
						 MeasureText(arrow, _fontSize) - 8;
	::DrawText(arrow, arrowX,
			   static_cast<int>(header.y + (header.height - _fontSize) / 2),
			   _fontSize, _textColor);
}

void Dropdown::drawOverlay() const {
	if (!_visible || !_open) return;
	const std::size_t selected = getSelected();
	DrawRectangleRec(listBounds(), _panelColor);
	for (std::size_t i = 0; i < _options.size(); ++i) {
		const raylib::Rectangle option = optionBounds(i);
		if (i == _hoveredOption)
			DrawRectangleRec(option, _hoverColor);
		else if (i == selected)
			DrawRectangleRec(option, _activeColor);
		drawText(_options[i], option);
	}
	DrawRectangleLinesEx(listBounds(), 1.0f, _borderColor);
}

std::string_view Dropdown::className() const noexcept {
	return "Dropdown";
}
