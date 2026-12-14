#include "SpatialGrid.hpp"

#include <algorithm>
#include <cmath>

std::size_t SpatialGrid::cellsAlong(float length, float cellSize) noexcept {
	if (!(cellSize > 0.0f)) return SpatialGrid::_maxCellsPerAxis;
	const float count = std::floor(length / cellSize);
	if (count < 1.0f) return 1;
	return std::min(static_cast<std::size_t>(count),
					SpatialGrid::_maxCellsPerAxis);
}

SpatialGrid::SpatialGrid() noexcept
	: _cellWidth(1.0f), _cellHeight(1.0f), _cols(1), _rows(1) {
}

SpatialGrid &SpatialGrid::rebuild(std::vector<Particle> &particles,
								  raylib::Vector2 worldSize, float cellSize) {
	_cols = cellsAlong(worldSize.x, cellSize);
	_rows = cellsAlong(worldSize.y, cellSize);
	_cellWidth = worldSize.x / static_cast<float>(_cols);
	_cellHeight = worldSize.y / static_cast<float>(_rows);

	const std::size_t count = particles.size();
	const std::size_t cells = _cols * _rows;
	_cellStart.assign(cells + 1, 0);
	_cellOf.resize(count);
	_scratch.resize(count);

	for (std::size_t i = 0; i < count; ++i) {
		const std::size_t cell = cellIndex(particles[i].getPosition());
		_cellOf[i] = static_cast<std::uint32_t>(cell);
		++_cellStart[cell + 1];
	}
	for (std::size_t c = 0; c < cells; ++c) _cellStart[c + 1] += _cellStart[c];

	_cursor.assign(_cellStart.begin(), _cellStart.end() - 1);
	for (std::size_t i = 0; i < count; ++i)
		_scratch[_cursor[_cellOf[i]]++] = particles[i];
	particles.swap(_scratch);
	return *this;
}

std::size_t SpatialGrid::cellIndex(raylib::Vector2 pos) const noexcept {
	return getRow(pos.y) * _cols + getColumn(pos.x);
}

std::size_t SpatialGrid::getCols() const noexcept {
	return _cols;
}

std::size_t SpatialGrid::getRows() const noexcept {
	return _rows;
}

std::size_t SpatialGrid::getColumn(float x) const noexcept {
	if (!(x > 0.0f)) return 0;
	return std::min(static_cast<std::size_t>(x / _cellWidth), _cols - 1);
}

std::size_t SpatialGrid::getRow(float y) const noexcept {
	if (!(y > 0.0f)) return 0;
	return std::min(static_cast<std::size_t>(y / _cellHeight), _rows - 1);
}

std::size_t SpatialGrid::getCellBegin(std::size_t col,
									  std::size_t row) const noexcept {
	return _cellStart[row * _cols + col];
}

std::size_t SpatialGrid::getCellEnd(std::size_t col,
									std::size_t row) const noexcept {
	return _cellStart[row * _cols + col + 1];
}
