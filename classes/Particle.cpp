#include "Particle.hpp"

#include <cmath>
#include <type_traits>

static_assert(std::is_trivially_copyable_v<Particle>,
			  "Particle must stay trivially copyable for performance");

Particle::Particle(raylib::Vector2 pos, raylib::Vector2 vel,
				   raylib::Vector2 acc, raylib::Color color) noexcept
	: _pos(pos), _vel(vel), _acc(acc), _color(color) {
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
	_pos.DrawCircle(_r, _color);
	return *this;
}
