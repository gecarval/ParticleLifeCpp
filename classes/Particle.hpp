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

  public:
	Particle(const raylib::Vector2 &pos = raylib::Vector2::Zero(),
			 const raylib::Vector2 &vel = raylib::Vector2::Zero(),
			 const raylib::Vector2 &acc = raylib::Vector2::Zero(),
			 const raylib::Color   &color = raylib::Color::White()) noexcept;
	Particle(Particle &&other) noexcept = default;
	Particle(const Particle &other) noexcept = default;
	Particle &operator=(Particle &&other) noexcept = default;
	Particle &operator=(const Particle &other) noexcept = default;
	~Particle() noexcept = default;

	Particle &attract(const Particle &other) noexcept;
	Particle &attractMutually(Particle &other) noexcept;
	float	  getAttractionForce(const Particle &other) const noexcept;
	Particle &update() noexcept;
	Particle &draw() noexcept;
};

#endif // PARTICLE_HPP
