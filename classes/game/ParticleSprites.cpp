#include "ParticleSprites.hpp"

#include <algorithm>
#include <cmath>

static float coverage(float distance, float innerRadius, float outerRadius) {
	const float insideOuter =
		std::clamp(outerRadius - distance + 0.5f, 0.0f, 1.0f);
	const float outsideInner =
		std::clamp(distance - innerRadius + 0.5f, 0.0f, 1.0f);
	return insideOuter * outsideInner;
}

ParticleSprites::ParticleSprites()
	: _disc(makeCircleTexture(_discSize, 0.0f)),
	  _ring(makeCircleTexture(_ringSize, _ringThickness)) {
}

raylib::Texture ParticleSprites::makeCircleTexture(int size, float thickness) {
	Image		image = GenImageColor(size, size, BLANK);
	Color	   *pixels = static_cast<Color *>(image.data);
	const float center = size / 2.0f;
	const float outerRadius = center - 1.0f;
	const float innerRadius = thickness > 0.0f ? outerRadius - thickness : 0.0f;

	for (int y = 0; y < size; ++y) {
		for (int x = 0; x < size; ++x) {
			const float distance =
				std::hypot(x + 0.5f - center, y + 0.5f - center);
			const float alpha = coverage(distance, innerRadius, outerRadius);
			pixels[y * size + x] =
				Color{255, 255, 255, static_cast<unsigned char>(alpha * 255)};
		}
	}

	raylib::Texture texture(image);
	UnloadImage(image);
	texture.GenMipmaps();
	texture.SetFilter(TEXTURE_FILTER_TRILINEAR);
	return texture;
}

void ParticleSprites::drawSprite(const raylib::Texture &texture,
								 raylib::Vector2 center, float radius,
								 raylib::Color color) noexcept {
	const Rectangle source{0.0f, 0.0f, static_cast<float>(texture.width),
						   static_cast<float>(texture.height)};
	const Rectangle destination{center.x - radius, center.y - radius,
								2.0f * radius, 2.0f * radius};
	DrawTexturePro(texture, source, destination, Vector2{0.0f, 0.0f}, 0.0f,
				   color);
}

void ParticleSprites::drawDisc(raylib::Vector2 center, float radius,
							   raylib::Color color) const noexcept {
	drawSprite(_disc, center, radius, color);
}

void ParticleSprites::drawRing(raylib::Vector2 center, float radius,
							   raylib::Color color) const noexcept {
	drawSprite(_ring, center, radius, color);
}

std::string_view ParticleSprites::className() const noexcept {
	return "ParticleSprites";
}
