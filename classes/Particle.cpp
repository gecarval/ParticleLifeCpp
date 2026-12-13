#include "Particle.hpp"

#include <cmath>
#include <type_traits>

static_assert(std::is_trivially_copyable_v<Particle>,
			  "Particle must stay trivially copyable for performance");
static_assert(Particle::_numColors <= 256,
			  "Particle::_type is a uint8_t index into the palette");

Particle::AttractionTable Particle::_attractionTable = {{
	{0.5f, -0.3f, 0.2f, 0.0f},
	{0.4f, 0.6f, -0.5f, 0.1f},
	{-0.2f, 0.3f, 0.4f, -0.6f},
	{0.1f, -0.4f, 0.5f, 0.3f},
}};

Particle::Particle(raylib::Vector2 pos, raylib::Vector2 vel,
				   raylib::Vector2 acc, std::uint8_t type) noexcept
	: _pos(pos), _vel(vel), _acc(acc), _type(type % _numColors) {
}

float Particle::getAttractionForce(const Particle &other) const noexcept {
	if ((other._pos - _pos).LengthSqr() < _repulsionDistSqr)
		return -_repulsionForce;
	return _attractionTable[_type][other._type];
}

Particle &Particle::attract(const Particle &other) noexcept {
	const raylib::Vector2 direction = other._pos - _pos;
	const float			  distSqr = direction.LengthSqr();
	if (distSqr > _minDistSqr) {
		const float invDist = 1.0f / std::sqrt(distSqr);
		const float invDistCubed = invDist * invDist * invDist;
		_acc += direction * (getAttractionForce(other) * invDistCubed);
	}
	return *this;
}

Particle &Particle::attractMutually(Particle &other) noexcept {
	const raylib::Vector2 direction = other._pos - _pos;
	const float			  distSqr = direction.LengthSqr();
	if (distSqr > _minDistSqr) {
		const float invDist = 1.0f / std::sqrt(distSqr);
		const float invDistCubed = invDist * invDist * invDist;
		_acc += direction * (getAttractionForce(other) * invDistCubed);
		other._acc -=
			direction * (other.getAttractionForce(*this) * invDistCubed);
	}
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

const Particle &Particle::draw() const noexcept {
	_pos.DrawCircle(_r, _palette[_type]);
	return *this;
}
