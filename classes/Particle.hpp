#ifndef PARTICLE_HPP
#define PARTICLE_HPP

#include "Color.hpp"
#include "Vector2.hpp"

class Particle {
  private:
	raylib::Vector2		   _pos;
	raylib::Vector2		   _vel;
	raylib::Vector2		   _acc;
	raylib::Color		   _color;
	static constexpr float _r = 10.0f;
	static constexpr float _minDistSqr = 1e-8f;

  public:
	Particle(raylib::Vector2 pos = raylib::Vector2::Zero(),
			 raylib::Vector2 vel = raylib::Vector2::Zero(),
			 raylib::Vector2 acc = raylib::Vector2::Zero(),
			 raylib::Color	 color = raylib::Color::White()) noexcept;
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
