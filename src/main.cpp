#include "Color.hpp"
#include "Functions.hpp"
#include "Vector2.hpp"
#include "Window.hpp"

int main(void) {
	constexpr float width = 1280;
	constexpr float height = 720;
	constexpr char	title[] = "Particle Life";
	raylib::Window	window(width, height, title);

	const raylib::Vector2 position(width / 2.0, height / 2.0);

	while (!window.ShouldClose()) {
		window.BeginDrawing().ClearBackground(raylib::Color::Black());
		raylib::DrawText("Hello World!", position.GetX(), position.GetY(), 16,
						 raylib::Color::White());
		window.EndDrawing();
	}
	return (0);
}
