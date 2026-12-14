#ifndef PARTICLE_HPP
#define PARTICLE_HPP

#include "ParticleSprites.hpp"
#include "SimulationSettings.hpp"
#include "Vector2.hpp"

#include <cstdint>

class Particle {
  public:
	using Forces = SimulationSettings::Forces;

  private:
	raylib::Vector2 _pos;
	raylib::Vector2 _vel;
	raylib::Vector2 _acc;
	std::uint8_t	_type;

	static constexpr float _minDistSqr = 1e-8f;

	static bool	 isInsideAttractionRadius(float			distSqr,
										  const Forces &forces) noexcept;
	static float scaledInverseDistanceCubed(float		  distSqr,
											const Forces &forces) noexcept;

  public:
	static raylib::Vector2
	sumAcceleration(const float *xs, const float *ys, const std::uint8_t *types,
					std::size_t count, raylib::Vector2 origin,
					std::uint8_t type, const Forces &forces) noexcept;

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

	float	  getAttractionForce(const Particle &other,
								 const Forces	&forces) const noexcept;
	float	  getAttractionForce(const Particle &other, float distSqr,
								 const Forces &forces) const noexcept;
	Particle &attract(const Particle &other, const Forces &forces) noexcept;
	Particle &attract(const Particle &other, raylib::Vector2 direction,
					  float distSqr, const Forces &forces) noexcept;
	Particle &attractMutually(Particle &other, const Forces &forces) noexcept;
	Particle &accelerate(raylib::Vector2 acceleration) noexcept;
	Particle &applyFriction(const float strength) noexcept;
	Particle &update() noexcept;
	Particle &wrap(raylib::Vector2 size) noexcept;

	const Particle &draw(const ParticleSprites	  &sprites,
						 const SimulationSettings &settings) const noexcept;

	raylib::Vector2 getPosition() const noexcept;
	raylib::Vector2 getVelocity() const noexcept;
	std::uint8_t	getType() const noexcept;
};

#endif // PARTICLE_HPP
