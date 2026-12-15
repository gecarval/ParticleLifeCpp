#ifndef ATTRACTIONPATTERN_HPP
#define ATTRACTIONPATTERN_HPP

#include "Object.hpp"

#include <array>
#include <cstddef>
#include <random>
#include <string>
#include <string_view>
#include <vector>

// Builds an attraction table from a shape instead of pure noise.
// Types sit on a ring and each value depends on how far apart they are.
class AttractionPattern : public Object {
  public:
	enum Kind : std::size_t {
		Random,
		Symmetric,
		Clusters,
		Snakes,
		Chase,
		Waves,
		Spirals,
		Gradient,
		Stripes,
		Ecosystems,
		KindCount
	};

	static constexpr std::size_t _maxTypes = 32;
	static constexpr std::size_t _ecosystems = 4;
	// An ecosystem block set to this picks a random shaped pattern.
	static constexpr Kind _anyShape = KindCount;

	using Table = std::array<std::array<float, _maxTypes>, _maxTypes>;
	using BlockKinds = std::array<Kind, _ecosystems>;

  private:
	Kind								  _kind;
	std::size_t							  _types;
	BlockKinds							  _blockKinds;
	std::mt19937						 &_rng;
	std::array<std::size_t, _maxTypes>	  _ringPosition;
	float								  _phase;
	std::uniform_real_distribution<float> _noise;

	float unitRandom();
	float shape(std::size_t offset);
	Kind  blockKind(std::size_t block);
	void  fillRandom(Table &table, std::size_t first);
	void  fillShaped(Table &table, std::size_t first);
	void  fillEcosystems(Table &table, std::size_t first);

  public:
	AttractionPattern(Kind kind, std::size_t types, std::mt19937 &rng,
					  const BlockKinds &blockKinds = anyShapeBlocks());
	AttractionPattern(AttractionPattern &&other) = delete;
	AttractionPattern(const AttractionPattern &other) = delete;
	AttractionPattern &operator=(AttractionPattern &&other) = delete;
	AttractionPattern &operator=(const AttractionPattern &other) = delete;
	~AttractionPattern() noexcept override = default;

	static const std::vector<std::string> &names();
	static const std::vector<std::string> &blockNames();
	static BlockKinds					   anyShapeBlocks() noexcept;
	static std::size_t ecosystemSize(std::size_t types) noexcept;

	// Fills the square of the table that starts at row and column first.
	void fill(Table &table, std::size_t first = 0);

	std::string_view className() const noexcept override;
};

#endif // ATTRACTIONPATTERN_HPP
