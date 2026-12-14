#include "Particle.hpp"

#include <algorithm>
#include <cmath>
#include <type_traits>

static_assert(std::is_trivially_copyable_v<Particle>,
			  "Particle must stay trivially copyable for performance");
static_assert(SimulationSettings::_maxTypes <= 256,
			  "Particle::_type is a uint8_t index into the palette");

Particle::Particle(raylib::Vector2 pos, raylib::Vector2 vel,
				   raylib::Vector2 acc, std::uint8_t type) noexcept
	: _pos(pos), _vel(vel), _acc(acc),
	  _type(type % SimulationSettings::_maxTypes) {
}

bool Particle::isInsideAttractionRadius(float		  distSqr,
										const Forces &forces) noexcept {
	return distSqr > _minDistSqr && distSqr <= forces.attractionDistSqr;
}

float Particle::scaledInverseDistanceCubed(float		 distSqr,
										   const Forces &forces) noexcept {
	if (distSqr < forces.coreDistSqr) distSqr = forces.coreDistSqr;
	const float inverseDistance = 1.0f / std::sqrt(distSqr);
	return forces.strength * inverseDistance * inverseDistance *
		   inverseDistance;
}

float Particle::getAttractionForce(const Particle &other,
								   const Forces	  &forces) const noexcept {
	return getAttractionForce(other, (other._pos - _pos).LengthSqr(), forces);
}

float Particle::getAttractionForce(const Particle &other, float distSqr,
								   const Forces &forces) const noexcept {
	if (distSqr < forces.repulsionDistSqr) return -forces.repulsionStrength;
	if (distSqr > forces.attractionDistSqr) return 0.0f;
	return forces.attraction[_type][other._type];
}

Particle &Particle::attract(const Particle &other,
							const Forces   &forces) noexcept {
	const raylib::Vector2 direction = other._pos - _pos;
	return attract(other, direction, direction.LengthSqr(), forces);
}

Particle &Particle::attract(const Particle &other, raylib::Vector2 direction,
							float distSqr, const Forces &forces) noexcept {
	if (!isInsideAttractionRadius(distSqr, forces)) return *this;
	const float scale = scaledInverseDistanceCubed(distSqr, forces);
	_acc += direction * (getAttractionForce(other, distSqr, forces) * scale);
	return *this;
}

Particle &Particle::attractMutually(Particle	 &other,
									const Forces &forces) noexcept {
	const raylib::Vector2 direction = other._pos - _pos;
	const float			  distSqr = direction.LengthSqr();
	if (!isInsideAttractionRadius(distSqr, forces)) return *this;
	const float scale = scaledInverseDistanceCubed(distSqr, forces);
	_acc += direction * (getAttractionForce(other, distSqr, forces) * scale);
	other._acc -=
		direction * (other.getAttractionForce(*this, distSqr, forces) * scale);
	return *this;
}

Particle &Particle::accelerate(raylib::Vector2 acceleration) noexcept {
	_acc += acceleration;
	return *this;
}

// Same physics as attract(), written branch-free over flat arrays so the
// compiler can process several neighbours per instruction. The particle
// itself sits at distance 0 and is dropped by the _minDistSqr test.
raylib::Vector2 Particle::sumAcceleration(const float *xs, const float *ys,
										  const std::uint8_t *types,
										  std::size_t		  count,
										  raylib::Vector2	  origin,
										  std::uint8_t		  type,
										  const Forces		 &forces) noexcept {
	const float *attraction = forces.attraction[type].data();
	const float	 attractionDistSqr = forces.attractionDistSqr;
	const float	 repulsionDistSqr = forces.repulsionDistSqr;
	const float	 repulsion = -forces.repulsionStrength;
	const float	 coreDistSqr = forces.coreDistSqr;
	const float	 strength = forces.strength;
	float		 ax = 0.0f;
	float		 ay = 0.0f;

#pragma omp simd reduction(+ : ax, ay)
	for (std::size_t j = 0; j < count; ++j) {
		const float dx = xs[j] - origin.x;
		const float dy = ys[j] - origin.y;
		const float distSqr = dx * dx + dy * dy;
		const bool	inRange =
			distSqr > _minDistSqr && distSqr <= attractionDistSqr;
		// Load unconditionally: a load inside the ternary would be a branch
		// and stop the loop from vectorising.
		const float pairAttraction = attraction[types[j]];
		const float force =
			distSqr < repulsionDistSqr ? repulsion : pairAttraction;
		const float inverse = 1.0f / std::sqrt(std::max(distSqr, coreDistSqr));
		const float scale =
			inRange ? force * strength * inverse * inverse * inverse : 0.0f;
		ax += dx * scale;
		ay += dy * scale;
	}
	return raylib::Vector2(ax, ay);
}

Particle &Particle::applyFriction(const float strength) noexcept {
	_vel *= 1.0f - strength;
	return *this;
}

Particle &Particle::update() noexcept {
	_vel += _acc;
	_pos += _vel;
	_acc = raylib::Vector2::Zero();
	return *this;
}

Particle &Particle::wrap(raylib::Vector2 size) noexcept {
	_pos.x -= size.x * std::floor(_pos.x / size.x);
	_pos.y -= size.y * std::floor(_pos.y / size.y);
	return *this;
}

const Particle &
Particle::draw(const ParticleSprites	&sprites,
			   const SimulationSettings &settings) const noexcept {
	sprites.drawDisc(_pos, settings.getRadius(), settings.getColor(_type));
	return *this;
}

raylib::Vector2 Particle::getPosition() const noexcept {
	return _pos;
}

raylib::Vector2 Particle::getVelocity() const noexcept {
	return _vel;
}

std::uint8_t Particle::getType() const noexcept {
	return _type;
}
