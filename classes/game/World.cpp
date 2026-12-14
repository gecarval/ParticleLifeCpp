#include "World.hpp"

#include "GpuSimulation.hpp"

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

template <typename RunVisitor>
void World::forEachNeighborRun(std::size_t index, RunVisitor &&visitRun) const {
	const std::size_t	  cols = _grid.getCols();
	const std::size_t	  rows = _grid.getRows();
	const raylib::Vector2 position = _particles[index].getPosition();
	const std::size_t	  col = _grid.getColumn(position.x);
	const std::size_t	  row = _grid.getRow(position.y);
	const bool wrapsX = col < _cellsPerRange || col + _cellsPerRange >= cols;
	const std::size_t firstCol = col - _cellsPerRange;
	const std::size_t lastCol = col + _cellsPerRange;

	for (std::size_t dy = 0; dy < _searchSpan; ++dy) {
		const std::size_t unwrappedRow = row + rows + dy - _cellsPerRange;
		const std::size_t neighborRow = unwrappedRow % rows;
		const float		  offsetY = wrapOffset(unwrappedRow, rows, _size.y);

		// A row's cells are contiguous unless the span wraps.
		if (!wrapsX) {
			visitRun(_grid.getCellBegin(firstCol, neighborRow),
					 _grid.getCellEnd(lastCol, neighborRow),
					 raylib::Vector2(position.x, position.y - offsetY));
			continue;
		}
		for (std::size_t dx = 0; dx < _searchSpan; ++dx) {
			const std::size_t unwrappedCol = col + cols + dx - _cellsPerRange;
			const std::size_t neighborCol = unwrappedCol % cols;
			const float		  offsetX = wrapOffset(unwrappedCol, cols, _size.x);
			const raylib::Vector2 origin(position.x - offsetX,
										 position.y - offsetY);
			visitRun(_grid.getCellBegin(neighborCol, neighborRow),
					 _grid.getCellEnd(neighborCol, neighborRow), origin);
		}
	}
}

template <typename Visitor>
void World::forEachNeighbor(std::size_t index, Visitor &&visit) const {
	if (isSmallGrid()) {
		forEachNeighborSmallGrid(index, visit);
		return;
	}
	forEachNeighborRun(index, [this, index, &visit](std::size_t		begin,
													std::size_t		end,
													raylib::Vector2 origin) {
		for (std::size_t j = begin; j < end; ++j) {
			if (j == index) continue;
			const Particle		 &other = _particles[j];
			const raylib::Vector2 direction = other.getPosition() - origin;
			visit(other, direction, direction.LengthSqr());
		}
	});
}

template <typename Visitor>
void World::forEachNeighborSmallGrid(std::size_t index, Visitor &visit) const {
	const std::size_t	  cols = _grid.getCols();
	const std::size_t	  rows = _grid.getRows();
	const raylib::Vector2 position = _particles[index].getPosition();
	const std::size_t	  col = _grid.getColumn(position.x);
	const std::size_t	  row = _grid.getRow(position.y);
	const bool			  allCols = cols < _searchSpan;
	const bool			  allRows = rows < _searchSpan;
	const std::size_t	  spanX = allCols ? cols : _searchSpan;
	const std::size_t	  spanY = allRows ? rows : _searchSpan;
	const std::size_t	  firstCol = allCols ? 0 : col + cols - _cellsPerRange;
	const std::size_t	  firstRow = allRows ? 0 : row + rows - _cellsPerRange;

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
	  _rng(std::random_device{}()), _useGpu(false), _gpuAhead(false),
	  _cpuDirty(true) {
	spawn(count);
}

World::~World() noexcept = default;

World &World::attachGpu(std::unique_ptr<GpuSimulation> gpu) {
	pullFromGpu();
	_gpu = std::move(gpu);
	_cpuDirty = true;
	return *this;
}

bool World::hasGpu() const noexcept {
	return _gpu != nullptr;
}

World &World::setGpuCompute(bool enabled) noexcept {
	_useGpu = enabled;
	return *this;
}

World &World::pullFromGpu() {
	if (!_gpu || !_gpuAhead) return *this;
	_gpu->download(_particles);
	_gpuAhead = false;
	_gridIsValid = false;
	return *this;
}

World &World::pushToGpu() {
	if (!_gpu || !_cpuDirty) return *this;
	_gpu->upload(_particles);
	_cpuDirty = false;
	return *this;
}

World &World::spawn(std::size_t count) {
	pullFromGpu();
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
	_cpuDirty = true;
	return *this;
}

World &World::clear() noexcept {
	_particles.clear();
	_gridIsValid = false;
	_gpuAhead = false;
	_cpuDirty = true;
	return *this;
}

World &World::update() {
	if (!_gpu || !_useGpu) return updateOnCpu();
	pushToGpu();
	_gpu->step(_settings, _size);
	_gpuAhead = true;
	_gridIsValid = false;
	return *this;
}

World &World::updateOnCpu() {
	pullFromGpu();
	const float cellSize =
		_settings.getAttractionDistance() / static_cast<float>(_cellsPerRange);
	_grid.rebuild(_particles, _size, cellSize);
	_gridIsValid = true;
	cacheNeighborData();
	computeForces();
	integrate();
	_cpuDirty = true;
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

World &World::cacheNeighborData() {
	const std::size_t count = _particles.size();
	_neighborX.resize(count);
	_neighborY.resize(count);
	_neighborType.resize(count);

#pragma omp parallel for schedule(static)
	for (std::size_t i = 0; i < count; ++i) {
		const raylib::Vector2 position = _particles[i].getPosition();
		_neighborX[i] = position.x;
		_neighborY[i] = position.y;
		_neighborType[i] = _particles[i].getType();
	}
	return *this;
}

bool World::isSmallGrid() const noexcept {
	return _grid.getCols() < _searchSpan || _grid.getRows() < _searchSpan;
}

World &World::computeForces() noexcept {
	const std::size_t		count = _particles.size();
	const Particle::Forces &forces = _settings.getForces();
	const bool				smallGrid = isSmallGrid();
	const float			   *xs = _neighborX.data();
	const float			   *ys = _neighborY.data();
	const std::uint8_t	   *types = _neighborType.data();

	// Particles are sorted by cell and cluster, so equal-sized static chunks
	// carry very unequal neighbour counts. Dynamic chunks keep every thread
	// busy and stop one preempted thread from stalling the whole frame.
#pragma omp parallel for schedule(dynamic, _forceChunkSize)
	for (std::size_t i = 0; i < count; ++i) {
		Particle &particle = _particles[i];
		if (smallGrid) {
			forEachNeighbor(i, [&particle, &forces](const Particle &other,
													raylib::Vector2 direction,
													float			distSqr) {
				particle.attract(other, direction, distSqr, forces);
			});
			continue;
		}
		const std::uint8_t type = particle.getType();
		raylib::Vector2	   acceleration = raylib::Vector2::Zero();
		forEachNeighborRun(i, [&](std::size_t begin, std::size_t end,
								  raylib::Vector2 origin) {
			acceleration +=
				Particle::sumAcceleration(xs + begin, ys + begin, types + begin,
										  end - begin, origin, type, forces);
		});
		particle.accelerate(acceleration);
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

World &World::draw(const ParticleSprites &sprites) {
	if (_gpu) {
		pushToGpu();
		_gpu->draw(_settings);
		return *this;
	}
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

World &World::setSize(raylib::Vector2 size) {
	pullFromGpu();
	_size.x = std::max(size.x, minWorldLength);
	_size.y = std::max(size.y, minWorldLength);
	for (Particle &particle : _particles) particle.wrap(_size);
	_gridIsValid = false;
	_cpuDirty = true;
	return *this;
}

std::size_t World::getParticleCount() const noexcept {
	return _particles.size();
}

std::string_view World::className() const noexcept {
	return "World";
}
