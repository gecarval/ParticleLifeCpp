#include "AttractionPattern.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

static constexpr float pi = 3.14159265359f;
static constexpr float twoPi = 2.0f * pi;
static constexpr float jitter = 0.1f;
// Each ecosystem holds together and pushes the others away a little.
static constexpr float ecosystemCohesion = 0.25f;
static constexpr float ecosystemRepulsion = -0.1f;

AttractionPattern::AttractionPattern(Kind kind, std::size_t types,
									 std::mt19937 &rng)
	: _kind(kind < KindCount ? kind : Random),
	  _types(std::clamp<std::size_t>(types, 1, _maxTypes)), _rng(rng),
	  _ringPosition(), _ecosystemKinds(), _phase(0.0f), _noise(-1.0f, 1.0f) {
	// A new ring order each time keeps the shape but swaps the colours.
	std::iota(_ringPosition.begin(), _ringPosition.begin() + _types, 0);
	std::shuffle(_ringPosition.begin(), _ringPosition.begin() + _types, _rng);
	_phase = std::uniform_real_distribution<float>(0.25f, 0.75f)(_rng) * pi;

	std::uniform_int_distribution<std::size_t> shapedKind(Clusters, Stripes);
	for (Kind &kind : _ecosystemKinds)
		kind = static_cast<Kind>(shapedKind(_rng));
}

const std::vector<std::string> &AttractionPattern::names() {
	static const std::vector<std::string> names = {
		"Random", "Symmetric", "Clusters", "Snakes",  "Chase",
		"Waves",  "Spirals",   "Gradient", "Stripes", "Ecosystems",
	};
	return names;
}

std::size_t AttractionPattern::ecosystemSize(std::size_t types) noexcept {
	return std::max<std::size_t>(1, (types + _ecosystems - 1) / _ecosystems);
}

float AttractionPattern::unitRandom() {
	return _noise(_rng);
}

float AttractionPattern::shape(Kind kind, std::size_t offset,
							   std::size_t ringSize) {
	const std::size_t distance = std::min(offset, ringSize - offset);
	const float		  angle =
		twoPi * static_cast<float>(offset) / static_cast<float>(ringSize);
	switch (kind) {
		case Clusters:
			return offset == 0 ? 1.0f : -0.4f + 0.6f * unitRandom();
		case Snakes:
			if (offset == 0) return 1.0f;
			return offset == 1 ? 0.2f : 0.0f;
		case Chase:
			if (offset == 0) return 0.4f;
			if (offset == 1) return 0.8f;
			return offset == ringSize - 1 ? -0.8f : -0.1f;
		case Waves:
			return std::cos(angle);
		// The phase shift makes each rule one-sided, so groups keep turning.
		case Spirals:
			return std::cos(angle - _phase);
		case Gradient:
			return 1.0f - 4.0f * static_cast<float>(distance) /
							  static_cast<float>(ringSize);
		case Stripes:
			if (offset == 0) return 1.0f;
			return offset % 2 == 0 ? 0.5f : -0.5f;
		default:
			return unitRandom();
	}
}

// Types are split into blocks along the table's diagonal, 8 x 8 at 32 types.
float AttractionPattern::ecosystemValue(std::size_t from, std::size_t to) {
	const std::size_t blockSize = ecosystemSize(_types);
	const std::size_t block = from / blockSize;
	if (block != to / blockSize) return ecosystemRepulsion;

	const std::size_t members = std::min(blockSize, _types - block * blockSize);
	const std::size_t offset = (to + members - from) % members;
	return shape(_ecosystemKinds[block], offset, members) + ecosystemCohesion;
}

float AttractionPattern::valueFor(std::size_t from, std::size_t to) {
	if (from >= _types || to >= _types) return unitRandom();
	if (_kind == Random || _kind == Symmetric) return unitRandom();

	float value = 0.0f;
	if (_kind == Ecosystems)
		value = ecosystemValue(from, to);
	else
		value = shape(
			_kind, (_ringPosition[to] + _types - _ringPosition[from]) % _types,
			_types);
	return std::clamp(value + jitter * unitRandom(), -1.0f, 1.0f);
}

bool AttractionPattern::isSymmetric() const noexcept {
	return _kind == Symmetric;
}

std::string_view AttractionPattern::className() const noexcept {
	return "AttractionPattern";
}
