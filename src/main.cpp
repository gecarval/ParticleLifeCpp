#include "Camera2D.hpp"
#include "Vector2.hpp"
#include "Window.hpp"
#include "World.hpp"

#include <algorithm>
#include <cmath>

constexpr float minZoom = 0.1f;
constexpr float maxZoom = 10.0f;
constexpr float wheelZoomStep = 0.1f;
constexpr float keyZoomSpeed = 1.5f;
constexpr float keyPanSpeed = 600.0f;

void ZoomAt(raylib::Camera2D &camera, raylib::Vector2 screenPoint,
			float factor) {
	const raylib::Vector2 worldPoint = camera.GetScreenToWorld(screenPoint);
	camera.SetOffset(screenPoint);
	camera.SetTarget(worldPoint);
	camera.SetZoom(std::clamp(camera.GetZoom() * factor, minZoom, maxZoom));
}

void PanWithMouse(raylib::Camera2D &camera) {
	if (!IsMouseButtonDown(MOUSE_BUTTON_RIGHT) &&
		!IsMouseButtonDown(MOUSE_BUTTON_MIDDLE))
		return;
	const raylib::Vector2 delta = GetMouseDelta();
	camera.SetTarget(raylib::Vector2(camera.GetTarget()) -
					 delta * (1.0f / camera.GetZoom()));
}

void PanWithKeyboard(raylib::Camera2D &camera, float dt) {
	raylib::Vector2 direction = raylib::Vector2::Zero();
	if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) direction.y -= 1.0f;
	if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) direction.y += 1.0f;
	if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) direction.x -= 1.0f;
	if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) direction.x += 1.0f;
	if (direction.LengthSqr() == 0.0f) return;
	camera.SetTarget(raylib::Vector2(camera.GetTarget()) +
					 direction.Normalize() *
						 (keyPanSpeed * dt / camera.GetZoom()));
}

void ZoomWithMouse(raylib::Camera2D &camera) {
	const float wheel = -GetMouseWheelMove();
	if (wheel == 0.0f) return;
	ZoomAt(camera, GetMousePosition(), std::pow(1.0f + wheelZoomStep, wheel));
}

void ZoomWithKeyboard(raylib::Window &window, raylib::Camera2D &camera,
					  float dt) {
	float direction = 0.0f;
	if (IsKeyDown(KEY_E) || IsKeyDown(KEY_EQUAL) || IsKeyDown(KEY_KP_ADD))
		direction += 1.0f;
	if (IsKeyDown(KEY_Q) || IsKeyDown(KEY_MINUS) || IsKeyDown(KEY_KP_SUBTRACT))
		direction -= 1.0f;
	if (direction == 0.0f) return;
	const raylib::Vector2 center(window.GetWidth() / 2.0f,
								 window.GetHeight() / 2.0f);
	ZoomAt(camera, center, std::pow(keyZoomSpeed, direction * dt));
}

void Input(raylib::Window &window, raylib::Camera2D &camera) {
	const float dt = window.GetFrameTime();
	PanWithMouse(camera);
	PanWithKeyboard(camera, dt);
	ZoomWithMouse(camera);
	ZoomWithKeyboard(window, camera, dt);
}

void Update(World &world) {
	world.update();
}

void Draw(raylib::Window &window, raylib::Camera2D &camera,
		  const World &world) {
	const raylib::Vector2 size = world.getSize();
	window.BeginDrawing().ClearBackground();
	camera.BeginMode();
	world.draw();
	DrawRectangleLines(0, 0, static_cast<int>(size.x), static_cast<int>(size.y),
					   DARKGRAY);
	camera.EndMode();
	window.EndDrawing();
}

int main(void) {
	constexpr float	 width = 1280;
	constexpr float	 height = 720;
	constexpr char	 title[] = "Particle Life";
	raylib::Window	 window(width, height, title);
	raylib::Camera2D camera(raylib::Vector2(width / 2, height / 2),
							raylib::Vector2(width / 2, height / 2));
	World			 world(raylib::Vector2(width, height), 2000);

	while (!window.ShouldClose()) {
		Input(window, camera);
		Update(world);
		Draw(window, camera, world);
	}
	return (0);
}
