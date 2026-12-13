#include "Slider.hpp"

#include <algorithm>
#include <cmath>

Slider::Slider(const std::string &label, float min, float max, float step,
			   const std::function<float()>		&getValue,
			   const std::function<void(float)> &setValue, raylib::Vector2 size)
	: UI(raylib::Rectangle(0, 0, size.x, size.y)), _label(label),
	  _min(std::min(min, max)), _max(std::max(min, max)), _step(step),
	  _getValue(getValue), _setValue(setValue), _hovered(false),
	  _dragging(false) {
}

float Slider::valueAt(float mouseX) const noexcept {
	const float ratio =
		std::clamp((mouseX - _bounds.x) / _bounds.width, 0.0f, 1.0f);
	float value = _min + ratio * (_max - _min);
	if (_step > 0.0f) value = _min + std::round((value - _min) / _step) * _step;
	return std::clamp(value, _min, _max);
}

int Slider::decimals() const noexcept {
	if (_step >= 1.0f) return 0;
	if (_step >= 0.1f) return 1;
	return 2;
}

bool Slider::update(raylib::Vector2 mouse) {
	if (!_visible) return false;
	_hovered = contains(mouse);
	if (_hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) _dragging = true;
	if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) _dragging = false;
	if (_dragging && _setValue) _setValue(valueAt(mouse.x));
	return _hovered || _dragging;
}

void Slider::draw() const {
	if (!_visible) return;
	const float value = getValue();
	const float ratio = (_max > _min) ? (value - _min) / (_max - _min) : 0.0f;
	const int	textY = static_cast<int>(_bounds.y);

	DrawText(_label.c_str(), static_cast<int>(_bounds.x), textY, _fontSize,
			 _textColor);
	const char *valueText = TextFormat("%.*f", decimals(), value);
	const int	valueWidth = MeasureText(valueText, _fontSize);
	DrawText(valueText,
			 static_cast<int>(_bounds.x + _bounds.width) - valueWidth, textY,
			 _fontSize, _textColor);

	const raylib::Rectangle track(_bounds.x, _bounds.y + _trackOffset,
								  _bounds.width, _trackHeight);
	const raylib::Rectangle filled(track.x, track.y, track.width * ratio,
								   track.height);
	DrawRectangleRec(track, _idleColor);
	DrawRectangleRec(filled, _activeColor);

	const raylib::Vector2 knob(track.x + filled.width,
							   track.y + track.height / 2);
	const raylib::Color	  knobColor =
		(_hovered || _dragging) ? _textColor : _borderColor;
	DrawCircleV(knob, _knobRadius, knobColor);
}

float Slider::getValue() const {
	if (!_getValue) return _min;
	return _getValue();
}

Slider &Slider::setMin(float min) noexcept {
	_min = std::min(min, _max);
	return *this;
}

std::string_view Slider::className() const noexcept {
	return "Slider";
}
