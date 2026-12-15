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
									 std::mt19937	  &rng,
									 const BlockKinds &blockKinds)
	: _kind(kind < KindCount ? kind : Random),
	  _types(std::clamp<std::size_t>(types, 1, _maxTypes)),
	  _blockKinds(blockKinds), _rng(rng), _ringPosition(), _phase(0.0f),
	  _noise(-1.0f, 1.0f) {
	// A new ring order each time keeps the shape but swaps the colours.
	std::iota(_ringPosition.begin(), _ringPosition.begin() + _types, 0);
	std::shuffle(_ringPosition.begin(), _ringPosition.begin() + _types, _rng);
	_phase = std::uniform_real_distribution<float>(0.25f, 0.75f)(_rng) * pi;
}

const std::vector<std::string> &AttractionPattern::names() {
	static const std::vector<std::string> names = {
		"Random", "Symmetric", "Clusters", "Snakes",  "Chase",
		"Waves",  "Spirals",   "Gradient", "Stripes", "Ecosystems",
	};
	return names;
}

// Same order as names(), with "Any shape" last for _anyShape.
const std::vector<std::string> &AttractionPattern::blockNames() {
	static const std::vector<std::string> blockNames = [] {
		std::vector<std::string> list = names();
		list.push_back("Any shape");
		return list;
	}();
	return blockNames;
}

AttractionPattern::BlockKinds AttractionPattern::anyShapeBlocks() noexcept {
	BlockKinds blocks{};
	blocks.fill(_anyShape);
	return blocks;
}

std::size_t AttractionPattern::ecosystemSize(std::size_t types) noexcept {
	return std::max<std::size_t>(1, (types + _ecosystems - 1) / _ecosystems);
}

float AttractionPattern::unitRandom() {
	return _noise(_rng);
}

float AttractionPattern::shape(std::size_t offset) {
	const std::size_t distance = std::min(offset, _types - offset);
	const float		  angle =
		twoPi * static_cast<float>(offset) / static_cast<float>(_types);
	switch (_kind) {
		case Clusters:
			return offset == 0 ? 1.0f : -0.4f + 0.6f * unitRandom();
		case Snakes:
			if (offset == 0) return 1.0f;
			return offset == 1 ? 0.2f : 0.0f;
		case Chase:
			if (offset == 0) return 0.4f;
			if (offset == 1) return 0.8f;
			return offset == _types - 1 ? -0.8f : -0.1f;
		case Waves:
			return std::cos(angle);
		// The phase shift makes each rule one-sided, so groups keep turning.
		case Spirals:
			return std::cos(angle - _phase);
		case Gradient:
			return 1.0f - 4.0f * static_cast<float>(distance) /
							  static_cast<float>(_types);
		case Stripes:
			if (offset == 0) return 1.0f;
			return offset % 2 == 0 ? 0.5f : -0.5f;
		default:
			return unitRandom();
	}
}

AttractionPattern::Kind AttractionPattern::blockKind(std::size_t block) {
	if (_blockKinds[block] < KindCount) return _blockKinds[block];
	std::uniform_int_distribution<std::size_t> shapedKind(Clusters, Stripes);
	return static_cast<Kind>(shapedKind(_rng));
}

void AttractionPattern::fillRandom(Table &table, std::size_t first) {
	for (std::size_t from = 0; from < _types; ++from)
		for (std::size_t to = 0; to < _types; ++to)
			table[first + from][first + to] = unitRandom();
	if (_kind != Symmetric) return;
	for (std::size_t from = 0; from < _types; ++from)
		for (std::size_t to = 0; to < from; ++to)
			table[first + from][first + to] = table[first + to][first + from];
}

void AttractionPattern::fillShaped(Table &table, std::size_t first) {
	for (std::size_t from = 0; from < _types; ++from) {
		for (std::size_t to = 0; to < _types; ++to) {
			const std::size_t offset =
				(_ringPosition[to] + _types - _ringPosition[from]) % _types;
			table[first + from][first + to] =
				std::clamp(shape(offset) + jitter * unitRandom(), -1.0f, 1.0f);
		}
	}
}

// Types are split into blocks along the table's diagonal, 8 x 8 at 32
// types. Each block is filled by its own pattern, ecosystems included.
void AttractionPattern::fillEcosystems(Table &table, std::size_t first) {
	const std::size_t size = ecosystemSize(_types);
	for (std::size_t from = 0; from < _types; ++from)
		for (std::size_t to = 0; to < _types; ++to)
			table[first + from][first + to] =
				ecosystemRepulsion + jitter * unitRandom();

	for (std::size_t start = 0, block = 0; start < _types;
		 start += size, ++block) {
		const std::size_t members = std::min(size, _types - start);
		AttractionPattern(blockKind(block), members, _rng)
			.fill(table, first + start);
		for (std::size_t from = start; from < start + members; ++from)
			for (std::size_t to = start; to < start + members; ++to) {
				float &value = table[first + from][first + to];
				value = std::min(value + ecosystemCohesion, 1.0f);
			}
	}
}

void AttractionPattern::fill(Table &table, std::size_t first) {
	if (_kind == Random || _kind == Symmetric)
		fillRandom(table, first);
	else if (_kind == Ecosystems && _types > 1)
		fillEcosystems(table, first);
	else
		fillShaped(table, first);
}

std::string_view AttractionPattern::className() const noexcept {
	return "AttractionPattern";
}
