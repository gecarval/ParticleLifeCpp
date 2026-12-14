#ifndef GPUSIMULATION_HPP
#define GPUSIMULATION_HPP

#include "GLFunctions.hpp"
#include "Object.hpp"
#include "Particle.hpp"
#include "SimulationSettings.hpp"
#include "Vector2.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string_view>
#include <vector>

// Runs the whole simulation step in OpenGL 4.3 compute shaders (grid build,
// counting sort, forces, integration) and draws the particles straight from
// the GPU buffers with one instanced draw call.
class GpuSimulation : public Object {
  private:
	enum Binding : GLuint {
		StateA,
		TypeA,
		StateB,
		TypeB,
		CellCount,
		CellStart,
		CellSlot,
		Attraction,
		BindingCount
	};

	struct Grid {
		GLuint cols;
		GLuint rows;
		float  cellWidth;
		float  cellHeight;
	};

	std::array<GLuint, BindingCount>	  _buffers;
	std::array<std::size_t, BindingCount> _capacity;
	GLuint								  _clearProgram;
	GLuint								  _countProgram;
	GLuint								  _scanProgram;
	GLuint								  _scatterProgram;
	GLuint								  _stepProgram;
	GLuint								  _drawProgram;
	GLuint								  _vertexArray;
	std::size_t							  _count;
	std::vector<float>					  _stagingState;
	std::vector<GLuint>					  _stagingTypes;

	static constexpr GLuint		 _groupSize = 256;
	static constexpr std::size_t _cellsPerRange = 2;

	GpuSimulation();
	bool buildPrograms();
	void reserve(Binding binding, std::size_t bytes);
	void write(Binding binding, const void *data, std::size_t bytes);
	void dispatch(GLuint program, std::size_t invocations) const;
	Grid gridFor(const SimulationSettings &settings,
				 raylib::Vector2		   worldSize) const noexcept;
	void setStepUniforms(const SimulationSettings &settings,
						 raylib::Vector2 worldSize, const Grid &grid) const;

  public:
	// Returns nullptr when the context lacks OpenGL 4.3 or a shader fails.
	static std::unique_ptr<GpuSimulation> create(gl::Loader loader);

	GpuSimulation(GpuSimulation &&other) = delete;
	GpuSimulation(const GpuSimulation &other) = delete;
	GpuSimulation &operator=(GpuSimulation &&other) = delete;
	GpuSimulation &operator=(const GpuSimulation &other) = delete;
	~GpuSimulation() noexcept override;

	GpuSimulation		&upload(const std::vector<Particle> &particles);
	GpuSimulation		&download(std::vector<Particle> &particles);
	GpuSimulation		&step(const SimulationSettings &settings,
							  raylib::Vector2			worldSize);
	const GpuSimulation &draw(const SimulationSettings &settings) const;
	GpuSimulation		&finish();

	std::string_view className() const noexcept override;
};

#endif // GPUSIMULATION_HPP
