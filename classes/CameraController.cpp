#include "CameraController.hpp"

#include <algorithm>
#include <cmath>

static raylib::Vector2 screenSize() {
	return raylib::Vector2(static_cast<float>(GetScreenWidth()),
						   static_cast<float>(GetScreenHeight()));
}

CameraController::CameraController()
	: _camera(), _screenSize(raylib::Vector2::Zero()) {
	_camera.SetZoom(1.0f);
}

CameraController &CameraController::update(bool mouseOverUI,
										   bool keyboardOverUI) {
	const float dt = GetFrameTime();
	followScreenSize();
	if (!mouseOverUI) {
		panWithMouse();
		zoomWithMouse();
	}
	if (!keyboardOverUI) {
		panWithKeyboard(dt);
		zoomWithKeyboard(dt);
	}
	return *this;
}

CameraController &CameraController::fitTo(raylib::Vector2 worldSize) {
	const raylib::Vector2 screen = screenSize();
	const float zoom = std::min(screen.x / worldSize.x, screen.y / worldSize.y);
	_camera.SetOffset(screen * 0.5f);
	_camera.SetTarget(worldSize * 0.5f);
	_camera.SetZoom(std::clamp(zoom * 0.95f, _minZoom, _maxZoom));
	_screenSize = screen;
	return *this;
}

CameraController &CameraController::followScreenSize() {
	const raylib::Vector2 screen = screenSize();
	if (screen == _screenSize) return *this;
	const raylib::Vector2 center = screen * 0.5f;
	const raylib::Vector2 worldCenter =
		_camera.GetScreenToWorld(_screenSize * 0.5f);
	_camera.SetOffset(center);
	_camera.SetTarget(worldCenter);
	_screenSize = screen;
	return *this;
}

CameraController &CameraController::begin() {
	_camera.BeginMode();
	return *this;
}

CameraController &CameraController::end() {
	_camera.EndMode();
	return *this;
}

CameraController &CameraController::zoomAt(raylib::Vector2 screenPoint,
										   float		   factor) {
	const raylib::Vector2 worldPoint = _camera.GetScreenToWorld(screenPoint);
	_camera.SetOffset(screenPoint);
	_camera.SetTarget(worldPoint);
	_camera.SetZoom(std::clamp(_camera.GetZoom() * factor, _minZoom, _maxZoom));
	return *this;
}

CameraController &CameraController::panWithMouse() {
	const bool dragging = IsMouseButtonDown(MOUSE_BUTTON_RIGHT) ||
						  IsMouseButtonDown(MOUSE_BUTTON_MIDDLE);
	if (!dragging) return *this;
	const raylib::Vector2 delta = GetMouseDelta();
	_camera.SetTarget(raylib::Vector2(_camera.GetTarget()) -
					  delta / _camera.GetZoom());
	return *this;
}

CameraController &CameraController::panWithKeyboard(float dt) {
	raylib::Vector2 direction = raylib::Vector2::Zero();
	if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) direction.y -= 1.0f;
	if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) direction.y += 1.0f;
	if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) direction.x -= 1.0f;
	if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) direction.x += 1.0f;
	if (direction.LengthSqr() == 0.0f) return *this;

	const float distance = _keyPanSpeed * dt / _camera.GetZoom();
	_camera.SetTarget(raylib::Vector2(_camera.GetTarget()) +
					  direction.Normalize() * distance);
	return *this;
}

CameraController &CameraController::zoomWithMouse() {
	const float wheel = -GetMouseWheelMove();
	if (wheel == 0.0f) return *this;
	return zoomAt(GetMousePosition(), std::pow(1.0f + _wheelZoomStep, wheel));
}

CameraController &CameraController::zoomWithKeyboard(float dt) {
	float direction = 0.0f;
	if (IsKeyDown(KEY_E) || IsKeyDown(KEY_EQUAL) || IsKeyDown(KEY_KP_ADD))
		direction += 1.0f;
	if (IsKeyDown(KEY_Q) || IsKeyDown(KEY_MINUS) || IsKeyDown(KEY_KP_SUBTRACT))
		direction -= 1.0f;
	if (direction == 0.0f) return *this;
	return zoomAt(screenSize() * 0.5f, std::pow(_keyZoomSpeed, direction * dt));
}

std::string_view CameraController::className() const noexcept {
	return "CameraController";
}
