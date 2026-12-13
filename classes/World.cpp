#include "World.hpp"

#include <algorithm>

World::World(raylib::Vector2 size, std::size_t count)
	: _size(size), _friction(0.1f), _rng(std::random_device{}()) {
	spawn(count);
}

World &World::spawn(std::size_t count) {
	std::uniform_real_distribution<float> x(0.0f, _size.x);
	std::uniform_real_distribution<float> y(0.0f, _size.y);
	std::uniform_int_distribution<int>	  type(
		0, static_cast<int>(Particle::getNumColors()) - 1);
	_particles.reserve(_particles.size() + count);
	for (std::size_t i = 0; i < count; ++i)
		_particles.emplace_back(
			raylib::Vector2(x(_rng), y(_rng)), raylib::Vector2::Zero(),
			raylib::Vector2::Zero(), static_cast<std::uint8_t>(type(_rng)));
	return *this;
}

World &World::clear() noexcept {
	_particles.clear();
	return *this;
}

World &World::update() {
	_grid.rebuild(_particles, _size, Particle::getAttractionDistance());
	computeForces();
	integrate();
	return *this;
}

raylib::Vector2 World::wrappedDelta(raylib::Vector2 from,
									raylib::Vector2 to) const noexcept {
	raylib::Vector2 delta(to.x - from.x, to.y - from.y);
	const float		halfWidth = _size.x * 0.5f;
	const float		halfHeight = _size.y * 0.5f;
	if (delta.x > halfWidth)
		delta.x -= _size.x;
	else if (delta.x < -halfWidth)
		delta.x += _size.x;
	if (delta.y > halfHeight)
		delta.y -= _size.y;
	else if (delta.y < -halfHeight)
		delta.y += _size.y;
	return delta;
}

static float wrapOffset(std::size_t unwrappedIndex, std::size_t count,
						float worldLength) noexcept {
	if (unwrappedIndex < count) return -worldLength;
	if (unwrappedIndex >= 2 * count) return worldLength;
	return 0.0f;
}

World &World::computeForces() noexcept {
	const std::size_t count = _particles.size();
	const std::size_t cols = _grid.getCols();
	const std::size_t rows = _grid.getRows();
	if (cols < 3 || rows < 3) return computeForcesSmallGrid();

#pragma omp parallel for schedule(static)
	for (std::size_t i = 0; i < count; ++i) {
		Particle			 &particle = _particles[i];
		const raylib::Vector2 position = particle.getPosition();
		const std::size_t	  col = _grid.getColumn(position.x);
		const std::size_t	  row = _grid.getRow(position.y);

		for (std::size_t dy = 0; dy < 3; ++dy) {
			const std::size_t unwrappedRow = row + rows + dy - 1;
			const std::size_t neighborRow = unwrappedRow % rows;
			const float		  offsetY = wrapOffset(unwrappedRow, rows, _size.y);

			for (std::size_t dx = 0; dx < 3; ++dx) {
				const std::size_t unwrappedCol = col + cols + dx - 1;
				const std::size_t neighborCol = unwrappedCol % cols;
				const float offsetX = wrapOffset(unwrappedCol, cols, _size.x);
				const raylib::Vector2 origin(position.x - offsetX,
											 position.y - offsetY);
				const std::size_t	  begin =
					_grid.getCellBegin(neighborCol, neighborRow);
				const std::size_t end =
					_grid.getCellEnd(neighborCol, neighborRow);

				for (std::size_t j = begin; j < end; ++j) {
					if (j == i) continue;
					const Particle		 &other = _particles[j];
					const raylib::Vector2 direction =
						other.getPosition() - origin;
					particle.attract(other, direction, direction.LengthSqr());
				}
			}
		}
	}
	return *this;
}

World &World::computeForcesSmallGrid() noexcept {
	const std::size_t count = _particles.size();
	const std::size_t cols = _grid.getCols();
	const std::size_t rows = _grid.getRows();

#pragma omp parallel for schedule(static)
	for (std::size_t i = 0; i < count; ++i) {
		Particle			 &particle = _particles[i];
		const raylib::Vector2 pos = particle.getPosition();
		const std::size_t	  col = _grid.getColumn(pos.x);
		const std::size_t	  row = _grid.getRow(pos.y);
		const std::size_t	  spanX = cols < 3 ? cols : 3;
		const std::size_t	  spanY = rows < 3 ? rows : 3;
		const std::size_t	  firstCol = cols < 3 ? 0 : col + cols - 1;
		const std::size_t	  firstRow = rows < 3 ? 0 : row + rows - 1;

		for (std::size_t dy = 0; dy < spanY; ++dy) {
			const std::size_t r = (firstRow + dy) % rows;
			for (std::size_t dx = 0; dx < spanX; ++dx) {
				const std::size_t c = (firstCol + dx) % cols;
				const std::size_t end = _grid.getCellEnd(c, r);
				for (std::size_t j = _grid.getCellBegin(c, r); j < end; ++j) {
					if (j == i) continue;
					const Particle		 &other = _particles[j];
					const raylib::Vector2 direction =
						wrappedDelta(pos, other.getPosition());
					particle.attract(other, direction, direction.LengthSqr());
				}
			}
		}
	}
	return *this;
}

World &World::integrate() noexcept {
	const std::size_t count = _particles.size();

#pragma omp parallel for schedule(static)
	for (std::size_t i = 0; i < count; ++i)
		_particles[i].applyFriction(_friction).update().wrap(_size);
	return *this;
}

const World &World::draw() const noexcept {
	for (const Particle &particle : _particles) particle.draw();
	return *this;
}

raylib::Vector2 World::getSize() const noexcept {
	return _size;
}

std::size_t World::getParticleCount() const noexcept {
	return _particles.size();
}

float World::getFriction() const noexcept {
	return _friction;
}

World &World::setFriction(float friction) noexcept {
	_friction = std::clamp(friction, 0.0f, 1.0f);
	return *this;
}

std::string_view World::className() const noexcept {
	return "World";
}
