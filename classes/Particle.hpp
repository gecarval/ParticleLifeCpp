#ifndef PARTICLE_HPP
#define PARTICLE_HPP

#include "Color.hpp"
#include "Vector2.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>

class Particle {
  public:
	static constexpr raylib::Color _palette[] = {RED, GREEN, BLUE, YELLOW};
	static constexpr std::size_t   _numColors = std::size(_palette);

	using AttractionTable =
		std::array<std::array<float, _numColors>, _numColors>;

	static AttractionTable _attractionTable;
	static constexpr float _repulsionDistance = 20.0f;
	static constexpr float _repulsionForce = 1.0f;

  private:
	raylib::Vector2		   _pos;
	raylib::Vector2		   _vel;
	raylib::Vector2		   _acc;
	std::uint8_t		   _type;
	static constexpr float _r = 10.0f;
	static constexpr float _minDistSqr = 1e-8f;
	static constexpr float _repulsionDistSqr =
		_repulsionDistance * _repulsionDistance;

  public:
	Particle(raylib::Vector2 pos = raylib::Vector2::Zero(),
			 raylib::Vector2 vel = raylib::Vector2::Zero(),
			 raylib::Vector2 acc = raylib::Vector2::Zero(),
			 std::uint8_t	 type = 0) noexcept;
	Particle(Particle &&other) noexcept = default;
	Particle(const Particle &other) noexcept = default;
	Particle &operator=(Particle &&other) noexcept = default;
	Particle &operator=(const Particle &other) noexcept = default;
	~Particle() noexcept = default;

	float			getAttractionForce(const Particle &other) const noexcept;
	Particle	   &attract(const Particle &other) noexcept;
	Particle	   &attractMutually(Particle &other) noexcept;
	Particle	   &applyFriction(const float strength = 0.1f) noexcept;
	Particle	   &update() noexcept;
	const Particle &draw() const noexcept;
};

#endif // PARTICLE_HPP
