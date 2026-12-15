#include "Particle.hpp"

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

std::uint8_t Particle::getType() const noexcept {
	return _type;
}
