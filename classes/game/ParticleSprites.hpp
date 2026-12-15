#ifndef PARTICLESPRITES_HPP
#define PARTICLESPRITES_HPP

#include "Color.hpp"
#include "Object.hpp"
#include "Texture.hpp"
#include "Vector2.hpp"

#include <string_view>

class ParticleSprites : public Object {
  private:
	raylib::Texture _disc;
	raylib::Texture _ring;

	static constexpr int   _discSize = 64;
	static constexpr int   _ringSize = 256;
	static constexpr float _ringThickness = 4.0f;

	static raylib::Texture makeCircleTexture(int size, float thickness);
	static void			   drawSprite(const raylib::Texture &texture,
									  raylib::Vector2 center, float radius,
									  raylib::Color color) noexcept;

  public:
	ParticleSprites();
	ParticleSprites(ParticleSprites &&other) noexcept = default;
	ParticleSprites(const ParticleSprites &other) = delete;
	ParticleSprites &operator=(ParticleSprites &&other) noexcept = default;
	ParticleSprites &operator=(const ParticleSprites &other) = delete;
	~ParticleSprites() noexcept override = default;

	void drawDisc(raylib::Vector2 center, float radius,
				  raylib::Color color) const noexcept;
	void drawRing(raylib::Vector2 center, float radius,
				  raylib::Color color) const noexcept;

	std::string_view className() const noexcept override;
};

#endif // PARTICLESPRITES_HPP
