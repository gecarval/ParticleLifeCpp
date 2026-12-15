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
	static constexpr std::size_t _links = _ecosystems * (_ecosystems - 1) / 2;
	// Extra choices for ecosystems and the links between them: a random
	// shaped pattern, or (links only) a small push that keeps them apart.
	static constexpr Kind _anyShape = KindCount;
	static constexpr Kind _separate = static_cast<Kind>(KindCount + 1);

	using Table = std::array<std::array<float, _maxTypes>, _maxTypes>;
	using BlockKinds = std::array<Kind, _ecosystems>;
	using LinkKinds = std::array<Kind, _links>;

  private:
	Kind								  _kind;
	std::size_t							  _types;
	BlockKinds							  _blockKinds;
	LinkKinds							  _linkKinds;
	std::mt19937						 &_rng;
	std::array<std::size_t, _maxTypes>	  _ringPosition;
	float								  _phase;
	std::uniform_real_distribution<float> _noise;

	float		unitRandom();
	float		shape(std::size_t offset);
	Kind		resolve(Kind choice);
	std::size_t blockMembers(std::size_t block) const noexcept;
	std::size_t ecosystemCount() const noexcept;
	void		fillRandom(Table &table, std::size_t first);
	void		fillShaped(Table &table, std::size_t first);
	void		fillEcosystems(Table &table, std::size_t first);
	void		fillBlock(Table &table, std::size_t first, std::size_t block);
	void		linkBlocks(Table &table, std::size_t first, std::size_t a,
						   std::size_t b);

  public:
	AttractionPattern(Kind kind, std::size_t types, std::mt19937 &rng,
					  const BlockKinds &blockKinds = anyShapeBlocks(),
					  const LinkKinds  &linkKinds = separateLinks());
	AttractionPattern(AttractionPattern &&other) = delete;
	AttractionPattern(const AttractionPattern &other) = delete;
	AttractionPattern &operator=(AttractionPattern &&other) = delete;
	AttractionPattern &operator=(const AttractionPattern &other) = delete;
	~AttractionPattern() noexcept override = default;

	static const std::vector<std::string> &names();
	static const std::vector<std::string> &blockNames();
	static const std::vector<std::string> &linkNames();
	static BlockKinds					   anyShapeBlocks() noexcept;
	static LinkKinds					   separateLinks() noexcept;
	static std::size_t linkIndex(std::size_t a, std::size_t b) noexcept;
	static std::size_t ecosystemSize(std::size_t types) noexcept;

	// Fills the square of the table that starts at row and column first.
	void fill(Table &table, std::size_t first = 0);
	// Refill one ecosystem or one link, leaving the rest of the table as is.
	void fillEcosystem(Table &table, std::size_t block);
	void fillLink(Table &table, std::size_t link);

	std::string_view className() const noexcept override;
};

#endif // ATTRACTIONPATTERN_HPP
