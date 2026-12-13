#include "Button.hpp"
#include "Camera2D.hpp"
#include "ContextMenu.hpp"
#include "FlexBox.hpp"
#include "Particle.hpp"
#include "ParticleSprites.hpp"
#include "Slider.hpp"
#include "Vector2.hpp"
#include "Window.hpp"
#include "World.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

constexpr float minZoom = 0.1f;
constexpr float maxZoom = 10.0f;
constexpr float wheelZoomStep = 0.1f;
constexpr float keyZoomSpeed = 1.5f;
constexpr float keyPanSpeed = 600.0f;
constexpr float rightClickMaxDrag = 5.0f;

struct AppState {
	bool		debugView = false;
	std::size_t spawnCount = 2000;
};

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

void Input(raylib::Window &window, raylib::Camera2D &camera, bool mouseOverUI) {
	const float dt = window.GetFrameTime();
	if (!mouseOverUI) {
		PanWithMouse(camera);
		ZoomWithMouse(camera);
	}
	PanWithKeyboard(camera, dt);
	ZoomWithKeyboard(window, camera, dt);
}

void FitCameraToWorld(raylib::Window &window, raylib::Camera2D &camera,
					  const World &world) {
	const raylib::Vector2 screen(static_cast<float>(window.GetWidth()),
								 static_cast<float>(window.GetHeight()));
	const raylib::Vector2 size = world.getSize();
	const float			  zoom = std::min(screen.x / size.x, screen.y / size.y);
	camera.SetOffset(screen * 0.5f);
	camera.SetTarget(size * 0.5f);
	camera.SetZoom(std::clamp(zoom * 0.95f, minZoom, maxZoom));
}

bool RightClicked(raylib::Vector2 mouse, raylib::Vector2 &pressPosition) {
	if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) pressPosition = mouse;
	if (!IsMouseButtonReleased(MOUSE_BUTTON_RIGHT)) return false;
	return mouse.Distance(pressPosition) <= rightClickMaxDrag;
}

void Respawn(World &world, const AppState &state) {
	world.clear().spawn(state.spawnCount);
}

FlexBox CreateSettingsPanel(World &world, AppState &state) {
	FlexBox panel("Settings (Tab)", raylib::Vector2(10, 40));
	panel.add<Slider>(
		"Colors", 1, Particle::_maxColors, 1,
		[] { return static_cast<float>(Particle::getNumColors()); },
		[](float value) {
			Particle::setNumColors(static_cast<std::size_t>(value));
		});
	panel.add<Slider>(
		"Attraction radius (x r)", 2, 40, 0.5f,
		[] { return Particle::getAttractionRange(); },
		[](float value) { Particle::setAttractionRange(value); });
	panel.add<Slider>(
		"Repulsion distance", 0, 100, 1,
		[] { return Particle::getRepulsionDistance(); },
		[](float value) { Particle::setRepulsionDistance(value); });
	panel.add<Slider>(
		"Repulsion force", 0, 10, 0.1f,
		[] { return Particle::getRepulsionForce(); },
		[](float value) { Particle::setRepulsionForce(value); });
	panel.add<Slider>(
		"Force scale", 0, 500, 1, [] { return Particle::getForceScale(); },
		[](float value) { Particle::setForceScale(value); });
	panel.add<Slider>(
		"Friction", 0, 1, 0.01f, [&world] { return world.getFriction(); },
		[&world](float value) { world.setFriction(value); });
	panel.add<Slider>(
		"World width", 500, 10000, 100, [&world] { return world.getSize().x; },
		[&world](float value) {
			world.setSize(raylib::Vector2(value, world.getSize().y));
		});
	panel.add<Slider>(
		"World height", 500, 10000, 100, [&world] { return world.getSize().y; },
		[&world](float value) {
			world.setSize(raylib::Vector2(world.getSize().x, value));
		});
	panel.add<Slider>(
		"Particles (on respawn)", 100, 20000, 100,
		[&state] { return static_cast<float>(state.spawnCount); },
		[&state](float value) {
			state.spawnCount = static_cast<std::size_t>(value);
		});
	panel.add<Button>("Randomize attraction",
					  [] { Particle::randomizeAttraction(); });
	panel.add<Button>("Respawn particles",
					  [&world, &state] { Respawn(world, state); });
	panel.add<Button>("Toggle debug view (F3)",
					  [&state] { state.debugView = !state.debugView; });
	return panel;
}

ContextMenu CreateContextMenu(raylib::Window &window, raylib::Camera2D &camera,
							  World &world, FlexBox &settings,
							  AppState &state) {
	ContextMenu menu;
	menu.addItem("Randomize attraction",
				 [] { Particle::randomizeAttraction(); });
	menu.addItem("Respawn particles",
				 [&world, &state] { Respawn(world, state); });
	menu.addItem("Toggle debug view",
				 [&state] { state.debugView = !state.debugView; });
	menu.addItem("Show / hide settings",
				 [&settings] { settings.setVisible(!settings.isVisible()); });
	menu.addItem("Fit camera to world", [&window, &camera, &world] {
		FitCameraToWorld(window, camera, world);
	});
	return menu;
}

bool UpdateUI(raylib::Vector2 mouse, FlexBox &settings, ContextMenu &menu) {
	if (menu.update(mouse)) return true;
	return settings.update(mouse);
}

void HandleShortcuts(FlexBox &settings, AppState &state) {
	if (IsKeyPressed(KEY_TAB)) settings.setVisible(!settings.isVisible());
	if (IsKeyPressed(KEY_F3)) state.debugView = !state.debugView;
}

void Draw(raylib::Window &window, raylib::Camera2D &camera, const World &world,
		  const ParticleSprites &sprites, const FlexBox &settings,
		  const ContextMenu &menu, const AppState &state) {
	const raylib::Vector2 size = world.getSize();
	window.BeginDrawing().ClearBackground();
	camera.BeginMode();
	world.draw(sprites);
	if (state.debugView) world.drawDebug(sprites);
	DrawRectangleLines(0, 0, static_cast<int>(size.x), static_cast<int>(size.y),
					   DARKGRAY);
	camera.EndMode();
	settings.draw();
	menu.draw();
	DrawFPS(10, 10);
	window.EndDrawing();
}

int main(void) {
	constexpr int	 width = 1280;
	constexpr int	 height = 720;
	constexpr char	 title[] = "Particle Life";
	raylib::Window	 window(width, height, title);
	ParticleSprites	 sprites;
	raylib::Camera2D camera;
	AppState		 state;
	World			 world(raylib::Vector2(4000, 3000), state.spawnCount);
	FlexBox			 settings = CreateSettingsPanel(world, state);
	ContextMenu		 menu =
		CreateContextMenu(window, camera, world, settings, state);
	raylib::Vector2 rightPressPosition = raylib::Vector2::Zero();

	FitCameraToWorld(window, camera, world);
	while (!window.ShouldClose()) {
		const raylib::Vector2 mouse = GetMousePosition();
		const bool			  mouseOverUI = UpdateUI(mouse, settings, menu);
		if (!mouseOverUI && RightClicked(mouse, rightPressPosition))
			menu.open(mouse);
		HandleShortcuts(settings, state);
		Input(window, camera, mouseOverUI);
		world.update();
		Draw(window, camera, world, sprites, settings, menu, state);
	}
	return (0);
}
