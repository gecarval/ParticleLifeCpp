#include "CameraController.hpp"
#include "Interface.hpp"
#include "ParticleSprites.hpp"
#include "Vector2.hpp"
#include "Window.hpp"
#include "World.hpp"

constexpr int	windowWidth = 1280;
constexpr int	windowHeight = 720;
constexpr char	windowTitle[] = "Particle Life";
constexpr float worldWidth = 4000.0f;
constexpr float worldHeight = 3000.0f;
constexpr int	initialParticles = 2000;

void DrawWorldBorder(const World &world) {
	const raylib::Vector2 size = world.getSize();
	DrawRectangleLines(0, 0, static_cast<int>(size.x), static_cast<int>(size.y),
					   DARKGRAY);
}

void Draw(raylib::Window &window, CameraController &camera, const World &world,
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
	raylib::Window	window(windowWidth, windowHeight, windowTitle);
	ParticleSprites sprites;
	World world(raylib::Vector2(worldWidth, worldHeight), initialParticles);
	CameraController camera;
	Interface		 interface(world, camera, initialParticles);

	SetExitKey(KEY_NULL);
	camera.fitTo(world.getSize());
	while (!window.ShouldClose()) {
		const bool mouseOverUI = interface.update();
		camera.update(mouseOverUI, interface.isTyping());
		world.update();
		Draw(window, camera, world, sprites, interface);
	}
	return (0);
}
