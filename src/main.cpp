#include "Color.hpp"
#include "Functions.hpp"
#include "Rectangle.hpp"
#include "Vector2.hpp"
#include "Window.hpp"

int main(void) {
	raylib::Window		  window(1280, 720, "Particle Life");
	raylib::Rectangle	  rec(200, 50);
	const raylib::Vector2 middle(window.GetWidth() / 2.0,
								 window.GetHeight() / 2.0);

	while (!window.ShouldClose()) {
		window.BeginDrawing().ClearBackground(raylib::Color::White());
		rec.Draw(middle, 0, raylib::Color::Black());
		raylib::DrawText("Hello World!", middle.GetX(), middle.GetY(), 16,
						 raylib::Color::Black());
		window.EndDrawing();
	}
	return (0);
}
