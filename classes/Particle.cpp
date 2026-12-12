#include "Particle.hpp"

#include <type_traits>

static_assert(std::is_trivially_copyable_v<Particle>,
			  "Particle must stay trivially copyable for performance");

Particle::Particle(raylib::Vector2 pos, raylib::Vector2 vel,
				   raylib::Vector2 acc) noexcept
	: _pos(pos), _vel(vel), _acc(acc) {
}
