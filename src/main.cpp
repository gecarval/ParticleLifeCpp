#include "CameraController.hpp"
#include "DisplaySettings.hpp"
#include "GpuSimulation.hpp"
#include "Interface.hpp"
#include "ParticleSprites.hpp"
#include "SimulationSettings.hpp"
#include "Vector2.hpp"
#include "Window.hpp"
#include "World.hpp"

constexpr int  minWindowWidth = 640;
constexpr int  minWindowHeight = 360;
constexpr char windowTitle[] = "Particle Life";

// raylib links GLFW statically; its loader gives access to GL 4.3 functions.
extern "C" gl::Proc glfwGetProcAddress(const char *name);

void DrawWorldBorder(const World &world) {
	const raylib::Vector2 size = world.getSize();
	DrawRectangleLines(0, 0, static_cast<int>(size.x), static_cast<int>(size.y),
					   DARKGRAY);
}

void Draw(raylib::Window &window, CameraController &camera, World &world,
		  const ParticleSprites &sprites, const Interface &interface) {
	window.BeginDrawing().ClearBackground();

	camera.begin();
	world.draw(sprites);
	if (interface.isDebugView()) world.drawDebug(sprites);
	DrawWorldBorder(world);
	camera.end();

	interface.draw();
	window.EndDrawing();
}

int main(void) {
	DisplaySettings display;
	display.loadFromFile(Interface::_displayPath);
	const DisplaySettings::Resolution resolution = display.getResolution();
	raylib::Window		window(resolution.width, resolution.height, windowTitle,
							   FLAG_WINDOW_RESIZABLE);
	ParticleSprites		sprites;
	SimulationSettings &settings = SimulationSettings::instance();
	settings.loadFromFile(Interface::_settingsPath);
	World world(settings.getWorldSize(), settings, settings.getParticleCount());
	world.attachGpu(GpuSimulation::create(glfwGetProcAddress));
	CameraController camera;
	Interface		 interface(world, camera, settings, display);

	SetExitKey(KEY_NULL);
	SetWindowMinSize(minWindowWidth, minWindowHeight);
	display.apply();
	camera.fitTo(world.getSize());
	while (!window.ShouldClose()) {
		const bool mouseOverUI = interface.update();
		camera.update(mouseOverUI, interface.isTyping());
		world.setGpuCompute(display.isGpuCompute() && !interface.isDebugView())
			.update();
		Draw(window, camera, world, sprites, interface);
	}
	return (0);
}
