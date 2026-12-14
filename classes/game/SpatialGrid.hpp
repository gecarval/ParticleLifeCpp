#ifndef SPATIALGRID_HPP
#define SPATIALGRID_HPP

#include "Particle.hpp"
#include "Vector2.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

class SpatialGrid {
  public:
	static constexpr std::size_t _maxCellsPerAxis = 1024;

	static std::size_t cellsAlong(float length, float cellSize) noexcept;

  private:
	float					   _cellWidth;
	float					   _cellHeight;
	std::size_t				   _cols;
	std::size_t				   _rows;
	std::vector<std::uint32_t> _cellStart;
	std::vector<std::uint32_t> _cursor;
	std::vector<std::uint32_t> _cellOf;
	std::vector<Particle>	   _scratch;

	std::size_t cellIndex(raylib::Vector2 pos) const noexcept;

  public:
	SpatialGrid() noexcept;
	SpatialGrid(SpatialGrid &&other) noexcept = default;
	SpatialGrid(const SpatialGrid &other) = default;
	SpatialGrid &operator=(SpatialGrid &&other) noexcept = default;
	SpatialGrid &operator=(const SpatialGrid &other) = default;
	~SpatialGrid() noexcept = default;

	SpatialGrid &rebuild(std::vector<Particle> &particles,
						 raylib::Vector2 worldSize, float cellSize);

	std::size_t getCols() const noexcept;
	std::size_t getRows() const noexcept;
	std::size_t getColumn(float x) const noexcept;
	std::size_t getRow(float y) const noexcept;
	std::size_t getCellBegin(std::size_t col, std::size_t row) const noexcept;
	std::size_t getCellEnd(std::size_t col, std::size_t row) const noexcept;
};

#endif // SPATIALGRID_HPP
