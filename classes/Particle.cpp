#include "Particle.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <type_traits>

static_assert(std::is_trivially_copyable_v<Particle>,
			  "Particle must stay trivially copyable for performance");
static_assert(Particle::_maxColors <= 256,
			  "Particle::_type is a uint8_t index into the palette");

static Particle::Palette makeDefaultPalette() noexcept {
	Particle::Palette palette{};
	for (std::size_t i = 0; i < palette.size(); ++i) {
		const float hue = std::fmod(static_cast<float>(i) * 137.508f, 360.0f);
		palette[i] = raylib::Color(::ColorFromHSV(hue, 0.85f, 0.95f));
	}
	return palette;
}

static Particle::AttractionTable makeRandomAttractionTable(float min,
														   float max) noexcept {
	static std::mt19937					  engine{std::random_device{}()};
	std::uniform_real_distribution<float> dist(std::fmin(min, max),
											   std::fmax(min, max));
	Particle::AttractionTable			  table;
	for (auto &row : table)
		for (float &value : row) value = dist(engine);
	return table;
}

std::size_t				  Particle::_numColors = 4;
Particle::Palette		  Particle::_palette = makeDefaultPalette();
Particle::AttractionTable Particle::_attractionTable =
	makeRandomAttractionTable(-1.0f, 1.0f);
float Particle::_repulsionDistance = 20.0f;
float Particle::_repulsionDistSqr = 20.0f * 20.0f;
float Particle::_repulsionForce = 1.0f;
float Particle::_radius = 10.0f;
float Particle::_coreDistSqr = 10.0f * 10.0f;
float Particle::_attractionRange = 15.0f;
float Particle::_attractionDistSqr = (15.0f * 10.0f) * (15.0f * 10.0f);
float Particle::_forceScale = 50.0f;

Particle::Particle(raylib::Vector2 pos, raylib::Vector2 vel,
				   raylib::Vector2 acc, std::uint8_t type) noexcept
	: _pos(pos), _vel(vel), _acc(acc), _type(type % _numColors) {
}

float Particle::getAttractionForce(const Particle &other) const noexcept {
	return getAttractionForce(other, (other._pos - _pos).LengthSqr());
}

float Particle::getAttractionForce(const Particle &other,
								   float		   distSqr) const noexcept {
	if (distSqr < _repulsionDistSqr) return -_repulsionForce;
	if (distSqr > _attractionDistSqr) return 0.0f;
	return _attractionTable[_type][other._type];
}

bool Particle::isInsideAttractionRadius(float distSqr) noexcept {
	return distSqr > _minDistSqr && distSqr <= _attractionDistSqr;
}

float Particle::scaledInverseDistanceCubed(float distSqr) noexcept {
	if (distSqr < _coreDistSqr) distSqr = _coreDistSqr;
	const float inverseDistance = 1.0f / std::sqrt(distSqr);
	return _forceScale * inverseDistance * inverseDistance * inverseDistance;
}

Particle &Particle::attract(const Particle &other) noexcept {
	const raylib::Vector2 direction = other._pos - _pos;
	return attract(other, direction, direction.LengthSqr());
}

Particle &Particle::attract(const Particle &other, raylib::Vector2 direction,
							float distSqr) noexcept {
	if (!isInsideAttractionRadius(distSqr)) return *this;
	const float scale = scaledInverseDistanceCubed(distSqr);
	_acc += direction * (getAttractionForce(other, distSqr) * scale);
	return *this;
}

Particle &Particle::attractMutually(Particle &other) noexcept {
	const raylib::Vector2 direction = other._pos - _pos;
	const float			  distSqr = direction.LengthSqr();
	if (!isInsideAttractionRadius(distSqr)) return *this;
	const float scale = scaledInverseDistanceCubed(distSqr);
	_acc += direction * (getAttractionForce(other, distSqr) * scale);
	other._acc -=
		direction * (other.getAttractionForce(*this, distSqr) * scale);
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

const Particle &Particle::draw(const ParticleSprites &sprites) const noexcept {
	sprites.drawDisc(_pos, _radius, _palette[_type]);
	return *this;
}

Particle &Particle::wrap(raylib::Vector2 size) noexcept {
	_pos.x -= size.x * std::floor(_pos.x / size.x);
	_pos.y -= size.y * std::floor(_pos.y / size.y);
	return *this;
}

raylib::Vector2 Particle::getPosition() const noexcept {
	return _pos;
}

std::size_t Particle::getNumColors() noexcept {
	return _numColors;
}

void Particle::setNumColors(std::size_t count) noexcept {
	if (count < _minColors) count = _minColors;
	if (count > _maxColors) count = _maxColors;
	_numColors = count;
}

raylib::Color Particle::getColor(std::size_t index) noexcept {
	return _palette[index % _maxColors];
}

void Particle::setColor(std::size_t index, raylib::Color color) noexcept {
	if (index < _maxColors) _palette[index] = color;
}

float Particle::getAttraction(std::size_t from, std::size_t to) noexcept {
	if (from >= _maxColors || to >= _maxColors) return 0.0f;
	return _attractionTable[from][to];
}

void Particle::setAttraction(std::size_t from, std::size_t to,
							 float value) noexcept {
	if (from < _maxColors && to < _maxColors)
		_attractionTable[from][to] = value;
}

void Particle::randomizeAttraction(float min, float max) noexcept {
	_attractionTable = makeRandomAttractionTable(min, max);
}

float Particle::getRepulsionDistance() noexcept {
	return _repulsionDistance;
}

void Particle::setRepulsionDistance(float distance) noexcept {
	if (distance < _radius) distance = _radius;
	_repulsionDistance = distance;
	_repulsionDistSqr = distance * distance;
}

float Particle::getRepulsionForce() noexcept {
	return _repulsionForce;
}

void Particle::setRepulsionForce(float force) noexcept {
	_repulsionForce = force;
}

void Particle::updateRadiusDependents() noexcept {
	const float attractionDistance = _attractionRange * _radius;
	_attractionDistSqr = attractionDistance * attractionDistance;
	_coreDistSqr = _radius * _radius;
}

float Particle::getRadius() noexcept {
	return _radius;
}

void Particle::setRadius(float radius) noexcept {
	_radius = std::clamp(radius, _minRadius, _maxRadius);
	updateRadiusDependents();
	if (_repulsionDistance < _radius) setRepulsionDistance(_radius);
}

float Particle::getAttractionRange() noexcept {
	return _attractionRange;
}

void Particle::setAttractionRange(float radii) noexcept {
	if (radii < 0.0f) radii = 0.0f;
	_attractionRange = radii;
	updateRadiusDependents();
}

float Particle::getAttractionDistance() noexcept {
	return _attractionRange * _radius;
}

float Particle::getForceScale() noexcept {
	return _forceScale;
}

void Particle::setForceScale(float scale) noexcept {
	if (scale < 0.0f) scale = 0.0f;
	_forceScale = scale;
}
