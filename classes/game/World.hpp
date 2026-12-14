#ifndef WORLD_HPP
#define WORLD_HPP

#include "Object.hpp"
#include "Particle.hpp"
#include "ParticleSprites.hpp"
#include "SimulationSettings.hpp"
#include "SpatialGrid.hpp"
#include "Vector2.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <random>
#include <string_view>
#include <vector>

class GpuSimulation;

class World : public Object {
  private:
	raylib::Vector2		  _size;
	std::vector<Particle> _particles;
	// Positions and types copied out in grid order: the force loop scans
	// these contiguous arrays instead of whole Particle structs.
	std::vector<float>		  _neighborX;
	std::vector<float>		  _neighborY;
	std::vector<std::uint8_t> _neighborType;
	SpatialGrid				  _grid;
	SimulationSettings		 &_settings;
	bool					  _gridIsValid;
	std::mt19937			  _rng;
	// Optional GPU backend. _gpuAhead: its buffers are newer than
	// _particles; _cpuDirty: _particles are newer than its buffers.
	std::unique_ptr<GpuSimulation> _gpu;
	bool						   _useGpu;
	bool						   _gpuAhead;
	bool						   _cpuDirty;

	static constexpr std::size_t _forceChunkSize = 64;
	// Cells are 1/_cellsPerRange of the attraction range, so neighbours sit
	// within _cellsPerRange cells; smaller cells mean fewer far-away checks.
	static constexpr std::size_t _cellsPerRange = 2;
	static constexpr std::size_t _searchSpan = 2 * _cellsPerRange + 1;

	raylib::Vector2 wrappedDelta(raylib::Vector2 from,
								 raylib::Vector2 to) const noexcept;
	World		   &pullFromGpu();
	World		   &pushToGpu();
	World		   &updateOnCpu();
	World		   &cacheNeighborData();
	World		   &computeForces() noexcept;
	bool			isSmallGrid() const noexcept;
	World		   &integrate() noexcept;

	template <typename RunVisitor>
	void forEachNeighborRun(std::size_t index, RunVisitor &&visitRun) const;
	template <typename Visitor>
	void forEachNeighbor(std::size_t index, Visitor &&visit) const;
	template <typename Visitor>
	void forEachNeighborSmallGrid(std::size_t index, Visitor &visit) const;

  public:
	World(raylib::Vector2 size, SimulationSettings &settings,
		  std::size_t count = 0);
	World(World &&other) = delete;
	World(const World &other) = delete;
	World &operator=(World &&other) = delete;
	World &operator=(const World &other) = delete;
	~World() noexcept override;

	World &attachGpu(std::unique_ptr<GpuSimulation> gpu);
	bool   hasGpu() const noexcept;
	World &setGpuCompute(bool enabled) noexcept;

	World		&spawn(std::size_t count);
	World		&clear() noexcept;
	World		&update();
	World		&draw(const ParticleSprites &sprites);
	const World &drawDebug(const ParticleSprites &sprites) const noexcept;

	raylib::Vector2 getSize() const noexcept;
	World		   &setSize(raylib::Vector2 size);
	std::size_t		getParticleCount() const noexcept;

	std::string_view className() const noexcept override;
};

#endif // WORLD_HPP
