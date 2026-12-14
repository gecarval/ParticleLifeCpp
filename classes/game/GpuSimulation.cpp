#include "GpuSimulation.hpp"

#include "GpuShaders.hpp"
#include "SpatialGrid.hpp"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

#include <algorithm>
#include <string>

static GLuint compileShader(GLenum stage, const char *source) {
	const GLuint shader = gl::CreateShader(stage);
	const char	*sources[] = {gl::shaderHeader(stage), source};
	gl::ShaderSource(shader, 2, sources, nullptr);
	gl::CompileShader(shader);
	GLint compiled = GL_FALSE;
	gl::GetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
	if (compiled == GL_TRUE) return shader;

	std::string log(1024, '\0');
	gl::GetShaderInfoLog(shader, static_cast<GLsizei>(log.size()), nullptr,
						 log.data());
	TraceLog(LOG_WARNING, "GPU: shader compile failed: %s", log.c_str());
	gl::DeleteShader(shader);
	return 0;
}

static GLuint linkProgram(std::initializer_list<GLuint> shaders) {
	GLuint program = gl::CreateProgram();
	for (GLuint shader : shaders) gl::AttachShader(program, shader);
	gl::LinkProgram(program);
	for (GLuint shader : shaders) gl::DeleteShader(shader);
	GLint linked = GL_FALSE;
	gl::GetProgramiv(program, GL_LINK_STATUS, &linked);
	if (linked == GL_TRUE) return program;

	std::string log(1024, '\0');
	gl::GetProgramInfoLog(program, static_cast<GLsizei>(log.size()), nullptr,
						  log.data());
	TraceLog(LOG_WARNING, "GPU: program link failed: %s", log.c_str());
	gl::DeleteProgram(program);
	return 0;
}

static GLuint computeProgram(const char *source) {
	const GLuint shader = compileShader(GL_COMPUTE_SHADER, source);
	return shader == 0 ? 0 : linkProgram({shader});
}

static GLint uniform(GLuint program, const char *name) {
	return gl::GetUniformLocation(program, name);
}

static GLuint toGLuint(std::size_t value) noexcept {
	return static_cast<GLuint>(value);
}

GpuSimulation::GpuSimulation()
	: _buffers(), _capacity(), _clearProgram(0), _countProgram(0),
	  _scanProgram(0), _scatterProgram(0), _stepProgram(0), _drawProgram(0),
	  _vertexArray(0), _count(0) {
}

std::unique_ptr<GpuSimulation> GpuSimulation::create(gl::Loader loader) {
	if (!gl::load(loader)) {
		TraceLog(LOG_WARNING,
				 "GPU: compute shaders unavailable, using the CPU");
		return nullptr;
	}
	std::unique_ptr<GpuSimulation> simulation(new GpuSimulation());
	if (!simulation->buildPrograms()) return nullptr;
	gl::GenBuffers(BindingCount, simulation->_buffers.data());
	gl::GenVertexArrays(1, &simulation->_vertexArray);
	TraceLog(LOG_INFO, "GPU: compute simulation ready");
	return simulation;
}

bool GpuSimulation::buildPrograms() {
	_clearProgram = computeProgram(GpuShaders::clearCells);
	_countProgram = computeProgram(GpuShaders::countCells);
	_scanProgram = computeProgram(GpuShaders::scanCells);
	_scatterProgram = computeProgram(GpuShaders::scatter);
	_stepProgram = computeProgram(GpuShaders::step);
	const GLuint vertex =
		compileShader(GL_VERTEX_SHADER, GpuShaders::particleVertex);
	const GLuint fragment =
		compileShader(GL_FRAGMENT_SHADER, GpuShaders::particleFragment);
	if (vertex != 0 && fragment != 0)
		_drawProgram = linkProgram({vertex, fragment});
	return _clearProgram && _countProgram && _scanProgram && _scatterProgram &&
		   _stepProgram && _drawProgram;
}

GpuSimulation::~GpuSimulation() noexcept {
	for (GLuint program : {_clearProgram, _countProgram, _scanProgram,
						   _scatterProgram, _stepProgram, _drawProgram})
		if (program != 0) gl::DeleteProgram(program);
	if (_buffers[0] != 0) gl::DeleteBuffers(BindingCount, _buffers.data());
	if (_vertexArray != 0) gl::DeleteVertexArrays(1, &_vertexArray);
}

void GpuSimulation::reserve(Binding binding, std::size_t bytes) {
	gl::BindBufferBase(GL_SHADER_STORAGE_BUFFER, binding, _buffers[binding]);
	if (bytes <= _capacity[binding]) return;
	const std::size_t grown = std::max(bytes, _capacity[binding] * 3 / 2);
	gl::BufferData(GL_SHADER_STORAGE_BUFFER, static_cast<GLsizeiptr>(grown),
				   nullptr, GL_DYNAMIC_DRAW);
	_capacity[binding] = grown;
}

void GpuSimulation::write(Binding binding, const void *data,
						  std::size_t bytes) {
	reserve(binding, bytes);
	gl::BufferSubData(GL_SHADER_STORAGE_BUFFER, 0,
					  static_cast<GLsizeiptr>(bytes), data);
}

void GpuSimulation::dispatch(GLuint program, std::size_t invocations) const {
	const std::size_t groups = (invocations + _groupSize - 1) / _groupSize;
	gl::UseProgram(program);
	gl::DispatchCompute(toGLuint(groups), 1, 1);
	gl::MemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}

GpuSimulation &GpuSimulation::upload(const std::vector<Particle> &particles) {
	_count = particles.size();
	_stagingState.resize(_count * 4);
	_stagingTypes.resize(_count);
	for (std::size_t i = 0; i < _count; ++i) {
		const raylib::Vector2 position = particles[i].getPosition();
		const raylib::Vector2 velocity = particles[i].getVelocity();
		_stagingState[i * 4 + 0] = position.x;
		_stagingState[i * 4 + 1] = position.y;
		_stagingState[i * 4 + 2] = velocity.x;
		_stagingState[i * 4 + 3] = velocity.y;
		_stagingTypes[i] = particles[i].getType();
	}
	write(StateA, _stagingState.data(), _stagingState.size() * sizeof(float));
	write(TypeA, _stagingTypes.data(), _stagingTypes.size() * sizeof(GLuint));
	return *this;
}

GpuSimulation &GpuSimulation::download(std::vector<Particle> &particles) {
	_stagingState.resize(_count * 4);
	_stagingTypes.resize(_count);
	gl::MemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);
	reserve(StateA, _stagingState.size() * sizeof(float));
	gl::GetBufferSubData(
		GL_SHADER_STORAGE_BUFFER, 0,
		static_cast<GLsizeiptr>(_stagingState.size() * sizeof(float)),
		_stagingState.data());
	reserve(TypeA, _stagingTypes.size() * sizeof(GLuint));
	gl::GetBufferSubData(
		GL_SHADER_STORAGE_BUFFER, 0,
		static_cast<GLsizeiptr>(_stagingTypes.size() * sizeof(GLuint)),
		_stagingTypes.data());

	particles.clear();
	particles.reserve(_count);
	for (std::size_t i = 0; i < _count; ++i) {
		const float *state = &_stagingState[i * 4];
		particles.emplace_back(raylib::Vector2(state[0], state[1]),
							   raylib::Vector2(state[2], state[3]),
							   raylib::Vector2::Zero(),
							   static_cast<std::uint8_t>(_stagingTypes[i]));
	}
	return *this;
}

GpuSimulation::Grid
GpuSimulation::gridFor(const SimulationSettings &settings,
					   raylib::Vector2			 worldSize) const noexcept {
	const float cellSize =
		settings.getAttractionDistance() / static_cast<float>(_cellsPerRange);
	const std::size_t cols = SpatialGrid::cellsAlong(worldSize.x, cellSize);
	const std::size_t rows = SpatialGrid::cellsAlong(worldSize.y, cellSize);
	return Grid{toGLuint(cols), toGLuint(rows),
				worldSize.x / static_cast<float>(cols),
				worldSize.y / static_cast<float>(rows)};
}

void GpuSimulation::setStepUniforms(const SimulationSettings &settings,
									raylib::Vector2			  worldSize,
									const Grid				 &grid) const {
	const SimulationSettings::Forces &forces = settings.getForces();
	for (GLuint program : {_clearProgram, _countProgram, _scanProgram,
						   _scatterProgram, _stepProgram}) {
		gl::UseProgram(program);
		gl::Uniform1ui(uniform(program, "uCount"), toGLuint(_count));
		gl::Uniform1ui(uniform(program, "uCells"), grid.cols * grid.rows);
		gl::Uniform2ui(uniform(program, "uGrid"), grid.cols, grid.rows);
		gl::Uniform2f(uniform(program, "uCellSize"), grid.cellWidth,
					  grid.cellHeight);
	}
	gl::UseProgram(_stepProgram);
	gl::Uniform2f(uniform(_stepProgram, "uWorld"), worldSize.x, worldSize.y);
	gl::Uniform1f(uniform(_stepProgram, "uAttractionDistSqr"),
				  forces.attractionDistSqr);
	gl::Uniform1f(uniform(_stepProgram, "uRepulsionDistSqr"),
				  forces.repulsionDistSqr);
	gl::Uniform1f(uniform(_stepProgram, "uRepulsion"),
				  -forces.repulsionStrength);
	gl::Uniform1f(uniform(_stepProgram, "uCoreDistSqr"), forces.coreDistSqr);
	gl::Uniform1f(uniform(_stepProgram, "uStrength"), forces.strength);
	gl::Uniform1f(uniform(_stepProgram, "uFriction"), settings.getFriction());
}

GpuSimulation &GpuSimulation::step(const SimulationSettings &settings,
								   raylib::Vector2			 worldSize) {
	if (_count == 0) return *this;
	const Grid		  grid = gridFor(settings, worldSize);
	const std::size_t cells = std::size_t(grid.cols) * grid.rows;

	reserve(StateA, _count * 4 * sizeof(float));
	reserve(TypeA, _count * sizeof(GLuint));
	reserve(StateB, _count * 4 * sizeof(float));
	reserve(TypeB, _count * sizeof(GLuint));
	reserve(CellCount, cells * sizeof(GLuint));
	reserve(CellStart, (cells + 1) * sizeof(GLuint));
	reserve(CellSlot, _count * 2 * sizeof(GLuint));
	write(Attraction, settings.getForces().attraction.data(),
		  sizeof(SimulationSettings::AttractionTable));
	setStepUniforms(settings, worldSize, grid);

	dispatch(_clearProgram, cells);
	dispatch(_countProgram, _count);
	gl::UseProgram(_scanProgram);
	gl::DispatchCompute(1, 1, 1);
	gl::MemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
	dispatch(_scatterProgram, _count);
	dispatch(_stepProgram, _count);
	gl::UseProgram(0);
	return *this;
}

const GpuSimulation &
GpuSimulation::draw(const SimulationSettings &settings) const {
	if (_count == 0) return *this;
	rlDrawRenderBatchActive();

	std::array<float, SimulationSettings::_maxTypes * 4> palette{};
	for (std::size_t type = 0; type < SimulationSettings::_maxTypes; ++type) {
		const ::Vector4 color = ColorNormalize(settings.getColor(type));
		palette[type * 4 + 0] = color.x;
		palette[type * 4 + 1] = color.y;
		palette[type * 4 + 2] = color.z;
		palette[type * 4 + 3] = color.w;
	}
	const Matrix mvp =
		MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection());

	gl::UseProgram(_drawProgram);
	gl::UniformMatrix4fv(uniform(_drawProgram, "uMvp"), 1, GL_FALSE,
						 MatrixToFloatV(mvp).v);
	gl::Uniform1f(uniform(_drawProgram, "uRadius"), settings.getRadius());
	gl::Uniform1f(uniform(_drawProgram, "uViewportWidth"),
				  static_cast<float>(rlGetFramebufferWidth()));
	gl::Uniform4fv(uniform(_drawProgram, "uPalette"),
				   SimulationSettings::_maxTypes, palette.data());
	gl::BindBufferBase(GL_SHADER_STORAGE_BUFFER, StateA, _buffers[StateA]);
	gl::BindBufferBase(GL_SHADER_STORAGE_BUFFER, TypeA, _buffers[TypeA]);
	// raylib culls back faces and its 2D projection flips Y, which would turn
	// the quads around; discs are symmetric, so draw both windings.
	rlDisableBackfaceCulling();
	gl::BindVertexArray(_vertexArray);
	gl::DrawArraysInstanced(GL_TRIANGLES, 0, 6, static_cast<GLsizei>(_count));
	gl::BindVertexArray(0);
	rlEnableBackfaceCulling();
	gl::UseProgram(0);
	return *this;
}

GpuSimulation &GpuSimulation::finish() {
	gl::Finish();
	return *this;
}

std::string_view GpuSimulation::className() const noexcept {
	return "GpuSimulation";
}
