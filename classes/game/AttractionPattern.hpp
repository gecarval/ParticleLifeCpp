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

  private:
	Kind								  _kind;
	std::size_t							  _types;
	std::mt19937						 &_rng;
	std::array<std::size_t, _maxTypes>	  _ringPosition;
	std::array<Kind, _ecosystems>		  _ecosystemKinds;
	float								  _phase;
	std::uniform_real_distribution<float> _noise;

	float shape(Kind kind, std::size_t offset, std::size_t ringSize);
	float ecosystemValue(std::size_t from, std::size_t to);
	float unitRandom();

  public:
	AttractionPattern(Kind kind, std::size_t types, std::mt19937 &rng);
	AttractionPattern(AttractionPattern &&other) = delete;
	AttractionPattern(const AttractionPattern &other) = delete;
	AttractionPattern &operator=(AttractionPattern &&other) = delete;
	AttractionPattern &operator=(const AttractionPattern &other) = delete;
	~AttractionPattern() noexcept override = default;

	static const std::vector<std::string> &names();
	static std::size_t ecosystemSize(std::size_t types) noexcept;

	float valueFor(std::size_t from, std::size_t to);
	bool  isSymmetric() const noexcept;

	std::string_view className() const noexcept override;
};

#endif // ATTRACTIONPATTERN_HPP
