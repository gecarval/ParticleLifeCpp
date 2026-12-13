#include "Particle.hpp"
#include "Vector2.hpp"

#include <type_traits>

static_assert(std::is_trivially_copyable_v<Particle>,
			  "Particle must stay trivially copyable for performance");

Particle::Particle(const raylib::Vector2 &pos, const raylib::Vector2 &vel,
				   const raylib::Vector2 &acc,
				   const raylib::Color	 &color) noexcept
	: _pos(pos), _vel(vel), _acc(acc), _color(color) {
}

Particle &Particle::attract(const Particle &other) noexcept {
	const raylib::Vector2 direction = other._pos - _pos;
	const float			  distance = direction.Length();
	if (distance > 0.00001f) {
		const float forceMagnitude =
			getAttractionForce(other) / (distance * distance);
		_acc += direction.Normalize() * forceMagnitude;
	}
	return *this;
}

Particle &Particle::attractMutually(Particle &other) noexcept {
	const raylib::Vector2 direction = other._pos - _pos;
	const float			  distance = direction.Length();
	if (distance > 0.0001f) {
		const float			  distSquared = distance * distance;
		const float			  force = getAttractionForce(other);
		const float			  forceMagnitude = force / distSquared;
		const float			  otherForce = other.getAttractionForce(*this);
		const float			  otherForceMagnitude = otherForce / distSquared;
		const raylib::Vector2 normalizedDirection = direction.Normalize();
		_acc += normalizedDirection * forceMagnitude;
		other._acc += -normalizedDirection * otherForceMagnitude;
	}
	return *this;
}

Particle &Particle::update() noexcept {
	_vel += _acc;
	_pos += _vel;
	_acc.Zero();
	_vel.Zero();
	return *this;
}

Particle &Particle::draw() noexcept {
	_pos.DrawCircle(_r, _color);
	return *this;
}
