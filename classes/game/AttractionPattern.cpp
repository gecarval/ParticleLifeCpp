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
									 const BlockKinds &blockKinds,
									 const LinkKinds  &linkKinds)
	: _kind(kind < KindCount ? kind : Random),
	  _types(std::clamp<std::size_t>(types, 1, _maxTypes)),
	  _blockKinds(blockKinds), _linkKinds(linkKinds), _rng(rng),
	  _ringPosition(), _phase(0.0f), _noise(-1.0f, 1.0f) {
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

// Same order again, with "Separate" after "Any shape" for _separate.
const std::vector<std::string> &AttractionPattern::linkNames() {
	static const std::vector<std::string> linkNames = [] {
		std::vector<std::string> list = blockNames();
		list.push_back("Separate");
		return list;
	}();
	return linkNames;
}

AttractionPattern::LinkKinds AttractionPattern::separateLinks() noexcept {
	LinkKinds links{};
	links.fill(_separate);
	return links;
}

// Pairs in order: 1-2, 1-3, 1-4, 2-3, 2-4, 3-4 (a < b).
std::size_t AttractionPattern::linkIndex(std::size_t a,
										 std::size_t b) noexcept {
	return a * (2 * _ecosystems - a - 1) / 2 + (b - a - 1);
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

AttractionPattern::Kind AttractionPattern::resolve(Kind choice) {
	if (choice < KindCount) return choice;
	std::uniform_int_distribution<std::size_t> shapedKind(Clusters, Stripes);
	return static_cast<Kind>(shapedKind(_rng));
}

std::size_t AttractionPattern::blockMembers(std::size_t block) const noexcept {
	const std::size_t size = ecosystemSize(_types);
	return std::min(size, _types - block * size);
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
std::size_t AttractionPattern::ecosystemCount() const noexcept {
	const std::size_t size = ecosystemSize(_types);
	return (_types + size - 1) / size;
}

void AttractionPattern::fillEcosystems(Table &table, std::size_t first) {
	const std::size_t count = ecosystemCount();
	for (std::size_t a = 0; a < count; ++a) {
		fillBlock(table, first, a);
		for (std::size_t b = a + 1; b < count; ++b)
			linkBlocks(table, first, a, b);
	}
}

void AttractionPattern::fillBlock(Table &table, std::size_t first,
								  std::size_t block) {
	const std::size_t start = first + block * ecosystemSize(_types);
	const std::size_t members = blockMembers(block);
	AttractionPattern(resolve(_blockKinds[block]), members, _rng)
		.fill(table, start);
	for (std::size_t from = start; from < start + members; ++from)
		for (std::size_t to = start; to < start + members; ++to)
			table[from][to] =
				std::min(table[from][to] + ecosystemCohesion, 1.0f);
}

// Slot of a member when two groups alternate (a0, b0, a1, b1, ...) and
// the larger one's extra members follow at the end.
static std::size_t interleavedSlot(std::size_t member, std::size_t ownCount,
								   std::size_t otherCount, std::size_t side) {
	const std::size_t shared = std::min(ownCount, otherCount);
	if (member < shared) return 2 * member + side;
	return 2 * shared + (member - shared);
}

// A link treats two ecosystems as one group under its pattern and keeps
// only the cells where one ecosystem acts on the other. The two sides
// alternate in that group, so patterns that group neighbours mix both.
void AttractionPattern::linkBlocks(Table &table, std::size_t first,
								   std::size_t a, std::size_t b) {
	const std::size_t size = ecosystemSize(_types);
	const std::size_t startA = first + a * size;
	const std::size_t startB = first + b * size;
	const std::size_t countA = blockMembers(a);
	const std::size_t countB = blockMembers(b);
	const Kind		  link = _linkKinds[linkIndex(a, b)];

	Table pair{};
	if (link == _separate) {
		for (auto &row : pair)
			for (float &value : row)
				value = ecosystemRepulsion + jitter * unitRandom();
	} else {
		AttractionPattern(resolve(link), countA + countB, _rng).fill(pair);
	}
	for (std::size_t row = 0; row < countA; ++row)
		for (std::size_t column = 0; column < countB; ++column) {
			const std::size_t slotA = interleavedSlot(row, countA, countB, 0);
			const std::size_t slotB =
				interleavedSlot(column, countB, countA, 1);
			table[startA + row][startB + column] = pair[slotA][slotB];
			table[startB + column][startA + row] = pair[slotB][slotA];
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

void AttractionPattern::fillEcosystem(Table &table, std::size_t block) {
	if (block < ecosystemCount()) fillBlock(table, 0, block);
}

void AttractionPattern::fillLink(Table &table, std::size_t link) {
	const std::size_t count = ecosystemCount();
	for (std::size_t a = 0; a < count; ++a)
		for (std::size_t b = a + 1; b < count; ++b)
			if (linkIndex(a, b) == link) linkBlocks(table, 0, a, b);
}

std::string_view AttractionPattern::className() const noexcept {
	return "AttractionPattern";
}
