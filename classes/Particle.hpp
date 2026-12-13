#ifndef PARTICLE_HPP
#define PARTICLE_HPP

#include "Vector2.hpp"

class Particle {
  private:
	raylib::Vector2		   _pos;
	raylib::Vector2		   _vel;
	raylib::Vector2		   _acc;
	static constexpr float _r = 10.0f;

  public:
	Particle(raylib::Vector2 pos = raylib::Vector2::Zero(),
			 raylib::Vector2 vel = raylib::Vector2::Zero(),
			 raylib::Vector2 acc = raylib::Vector2::Zero()) noexcept;
	Particle(Particle &&other) noexcept = default;
	Particle(const Particle &other) noexcept = default;
	Particle &operator=(Particle &&other) noexcept = default;
	Particle &operator=(const Particle &other) noexcept = default;
	~Particle() noexcept = default;
};

#endif // PARTICLE_HPP
