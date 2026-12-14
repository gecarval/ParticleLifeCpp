#include "World.hpp"

#include <algorithm>

static constexpr raylib::Color debugAttractionRadiusColor =
	raylib::Color(255, 255, 255, 40);
static constexpr raylib::Color debugRepulsionRadiusColor =
	raylib::Color(230, 41, 55, 60);
static constexpr raylib::Color debugAttractColor =
	raylib::Color(0, 228, 48, 160);
static constexpr raylib::Color debugRepelColor =
	raylib::Color(230, 41, 55, 160);
static constexpr float minWorldLength = 100.0f;

static float wrapOffset(std::size_t unwrappedIndex, std::size_t count,
						float worldLength) noexcept {
	if (unwrappedIndex < count) return -worldLength;
	if (unwrappedIndex >= 2 * count) return worldLength;
	return 0.0f;
}

template <typename Visitor>
void World::forEachNeighbor(std::size_t index, Visitor &&visit) const {
	const std::size_t cols = _grid.getCols();
	const std::size_t rows = _grid.getRows();
	if (cols < 3 || rows < 3) {
		forEachNeighborSmallGrid(index, visit);
		return;
	}

	const raylib::Vector2 position = _particles[index].getPosition();
	const std::size_t	  col = _grid.getColumn(position.x);
	const std::size_t	  row = _grid.getRow(position.y);

	for (std::size_t dy = 0; dy < 3; ++dy) {
		const std::size_t unwrappedRow = row + rows + dy - 1;
		const std::size_t neighborRow = unwrappedRow % rows;
		const float		  offsetY = wrapOffset(unwrappedRow, rows, _size.y);

		for (std::size_t dx = 0; dx < 3; ++dx) {
			const std::size_t unwrappedCol = col + cols + dx - 1;
			const std::size_t neighborCol = unwrappedCol % cols;
			const float		  offsetX = wrapOffset(unwrappedCol, cols, _size.x);
			const raylib::Vector2 origin(position.x - offsetX,
										 position.y - offsetY);
			const std::size_t	  begin =
				_grid.getCellBegin(neighborCol, neighborRow);
			const std::size_t end = _grid.getCellEnd(neighborCol, neighborRow);

			for (std::size_t j = begin; j < end; ++j) {
				if (j == index) continue;
				const Particle		 &other = _particles[j];
				const raylib::Vector2 direction = other.getPosition() - origin;
				visit(other, direction, direction.LengthSqr());
			}
		}
	}
}

template <typename Visitor>
void World::forEachNeighborSmallGrid(std::size_t index, Visitor &visit) const {
	const std::size_t	  cols = _grid.getCols();
	const std::size_t	  rows = _grid.getRows();
	const raylib::Vector2 position = _particles[index].getPosition();
	const std::size_t	  col = _grid.getColumn(position.x);
	const std::size_t	  row = _grid.getRow(position.y);
	const std::size_t	  spanX = cols < 3 ? cols : 3;
	const std::size_t	  spanY = rows < 3 ? rows : 3;
	const std::size_t	  firstCol = cols < 3 ? 0 : col + cols - 1;
	const std::size_t	  firstRow = rows < 3 ? 0 : row + rows - 1;

	for (std::size_t dy = 0; dy < spanY; ++dy) {
		const std::size_t neighborRow = (firstRow + dy) % rows;
		for (std::size_t dx = 0; dx < spanX; ++dx) {
			const std::size_t neighborCol = (firstCol + dx) % cols;
			const std::size_t begin =
				_grid.getCellBegin(neighborCol, neighborRow);
			const std::size_t end = _grid.getCellEnd(neighborCol, neighborRow);

			for (std::size_t j = begin; j < end; ++j) {
				if (j == index) continue;
				const Particle		 &other = _particles[j];
				const raylib::Vector2 direction =
					wrappedDelta(position, other.getPosition());
				visit(other, direction, direction.LengthSqr());
			}
		}
	}
}

World::World(raylib::Vector2 size, SimulationSettings &settings,
			 std::size_t count)
	: _size(size), _settings(settings), _gridIsValid(false),
	  _rng(std::random_device{}()) {
	spawn(count);
}

World &World::spawn(std::size_t count) {
	std::uniform_real_distribution<float> x(0.0f, _size.x);
	std::uniform_real_distribution<float> y(0.0f, _size.y);
	std::uniform_int_distribution<int>	  type(
		0, static_cast<int>(_settings.getTypeCount()) - 1);
	_particles.reserve(_particles.size() + count);
	for (std::size_t i = 0; i < count; ++i)
		_particles.emplace_back(
			raylib::Vector2(x(_rng), y(_rng)), raylib::Vector2::Zero(),
			raylib::Vector2::Zero(), static_cast<std::uint8_t>(type(_rng)));
	_gridIsValid = false;
	return *this;
}

World &World::clear() noexcept {
	_particles.clear();
	_gridIsValid = false;
	return *this;
}

World &World::update() {
	_grid.rebuild(_particles, _size, _settings.getAttractionDistance());
	_gridIsValid = true;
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

World &World::computeForces() noexcept {
	const std::size_t		count = _particles.size();
	const Particle::Forces &forces = _settings.getForces();

	// Particles are sorted by cell and cluster, so equal-sized static chunks
	// carry very unequal neighbour counts. Dynamic chunks keep every thread
	// busy and stop one preempted thread from stalling the whole frame.
#pragma omp parallel for schedule(dynamic, _forceChunkSize)
	for (std::size_t i = 0; i < count; ++i) {
		Particle &particle = _particles[i];
		forEachNeighbor(i, [&particle, &forces](const Particle &other,
												raylib::Vector2 direction,
												float			distSqr) {
			particle.attract(other, direction, distSqr, forces);
		});
	}
	return *this;
}

World &World::integrate() noexcept {
	const std::size_t count = _particles.size();
	const float		  friction = _settings.getFriction();

#pragma omp parallel for schedule(static)
	for (std::size_t i = 0; i < count; ++i)
		_particles[i].applyFriction(friction).update().wrap(_size);
	return *this;
}

const World &World::draw(const ParticleSprites &sprites) const noexcept {
	for (const Particle &particle : _particles)
		particle.draw(sprites, _settings);
	return *this;
}

const World &World::drawDebug(const ParticleSprites &sprites) const noexcept {
	if (!_gridIsValid) return *this;
	const Particle::Forces &forces = _settings.getForces();
	const float attractionRadius = _settings.getAttractionDistance();
	const float repulsionRadius = _settings.getRepulsionDistance();

	for (std::size_t i = 0; i < _particles.size(); ++i) {
		const Particle		 &particle = _particles[i];
		const raylib::Vector2 position = particle.getPosition();
		sprites.drawRing(position, attractionRadius,
						 debugAttractionRadiusColor);
		sprites.drawDisc(position, repulsionRadius, debugRepulsionRadiusColor);

		forEachNeighbor(i, [&particle, &forces, position](
							   const Particle &other, raylib::Vector2 direction,
							   float distSqr) {
			const float force =
				particle.getAttractionForce(other, distSqr, forces);
			if (force == 0.0f) return;
			const raylib::Color color =
				force > 0.0f ? debugAttractColor : debugRepelColor;
			DrawLineV(position, position + direction * 0.5f, color);
		});
	}
	return *this;
}

raylib::Vector2 World::getSize() const noexcept {
	return _size;
}

World &World::setSize(raylib::Vector2 size) noexcept {
	_size.x = std::max(size.x, minWorldLength);
	_size.y = std::max(size.y, minWorldLength);
	for (Particle &particle : _particles) particle.wrap(_size);
	_gridIsValid = false;
	return *this;
}

std::size_t World::getParticleCount() const noexcept {
	return _particles.size();
}

std::string_view World::className() const noexcept {
	return "World";
}
