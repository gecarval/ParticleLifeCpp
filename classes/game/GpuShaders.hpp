#ifndef GPUSHADERS_HPP
#define GPUSHADERS_HPP

// GLSL sources for GpuSimulation, without a #version line: GpuSimulation
// prepends one for the context (430, or 330 plus the ARB extensions that
// raylib's 3.3 context exposes). Buffer bindings are shared by every pass:
//   0 stateA  vec4(pos, vel), simulation output, read by the renderer
//   1 typeA   uint
//   2 stateB  vec4(pos, vel) sorted by grid cell, read by the force pass
//   3 typeB   uint, sorted like stateB
//   4 cellCount, 5 cellStart (exclusive prefix, cells + 1 entries)
//   6 cellSlot uvec2(cell, slot inside the cell) per particle
//   7 attraction float[32 * 32]
namespace GpuShaders {

inline constexpr const char *clearCells = R"(layout(local_size_x = 256) in;
layout(std430, binding = 4) writeonly buffer CellCount { uint cellCount[]; };
uniform uint uCells;

void main() {
	uint cell = gl_GlobalInvocationID.x;
	if (cell < uCells) cellCount[cell] = 0u;
}
)";

inline constexpr const char *countCells = R"(layout(local_size_x = 256) in;
layout(std430, binding = 0) readonly buffer StateA { vec4 stateA[]; };
layout(std430, binding = 4) buffer CellCount { uint cellCount[]; };
layout(std430, binding = 6) writeonly buffer CellSlot { uvec2 cellSlot[]; };
uniform uint  uCount;
uniform uvec2 uGrid;
uniform vec2  uCellSize;

void main() {
	uint i = gl_GlobalInvocationID.x;
	if (i >= uCount) return;
	uvec2 cell = min(uvec2(max(stateA[i].xy / uCellSize, vec2(0.0))), uGrid - 1u);
	uint  index = cell.y * uGrid.x + cell.x;
	cellSlot[i] = uvec2(index, atomicAdd(cellCount[index], 1u));
}
)";

// One workgroup: each thread sums a chunk of cells, the 1024 partial sums are
// scanned in shared memory, then each thread writes its chunk's offsets.
inline constexpr const char *scanCells = R"(layout(local_size_x = 1024) in;
layout(std430, binding = 4) readonly buffer CellCount { uint cellCount[]; };
layout(std430, binding = 5) writeonly buffer CellStart { uint cellStart[]; };
uniform uint uCells;
shared uint partial[1024];

void main() {
	uint thread = gl_LocalInvocationID.x;
	uint chunk = (uCells + 1023u) / 1024u;
	uint begin = min(thread * chunk, uCells);
	uint end = min(begin + chunk, uCells);
	uint sum = 0u;
	for (uint cell = begin; cell < end; ++cell) sum += cellCount[cell];
	partial[thread] = sum;
	barrier();

	for (uint offset = 1u; offset < 1024u; offset <<= 1u) {
		uint value = thread >= offset ? partial[thread - offset] : 0u;
		barrier();
		partial[thread] += value;
		barrier();
	}

	uint running = partial[thread] - sum;
	for (uint cell = begin; cell < end; ++cell) {
		cellStart[cell] = running;
		running += cellCount[cell];
	}
	if (thread == 1023u) cellStart[uCells] = partial[1023];
}
)";

inline constexpr const char *scatter = R"(layout(local_size_x = 256) in;
layout(std430, binding = 0) readonly buffer StateA { vec4 stateA[]; };
layout(std430, binding = 1) readonly buffer TypeA { uint typeA[]; };
layout(std430, binding = 2) writeonly buffer StateB { vec4 stateB[]; };
layout(std430, binding = 3) writeonly buffer TypeB { uint typeB[]; };
layout(std430, binding = 5) readonly buffer CellStart { uint cellStart[]; };
layout(std430, binding = 6) readonly buffer CellSlot { uvec2 cellSlot[]; };
uniform uint uCount;

void main() {
	uint i = gl_GlobalInvocationID.x;
	if (i >= uCount) return;
	uvec2 slot = cellSlot[i];
	uint  target = cellStart[slot.x] + slot.y;
	stateB[target] = stateA[i];
	typeB[target] = typeA[i];
}
)";

// Same physics as Particle::attract + World::integrate. Neighbours are read
// from the cell-sorted copy; when a row of the 5x5 search does not wrap its
// cells are contiguous and scanned as one run.
inline constexpr const char *step = R"(layout(local_size_x = 256) in;
layout(std430, binding = 0) writeonly buffer StateA { vec4 stateA[]; };
layout(std430, binding = 1) writeonly buffer TypeA { uint typeA[]; };
layout(std430, binding = 2) readonly buffer StateB { vec4 stateB[]; };
layout(std430, binding = 3) readonly buffer TypeB { uint typeB[]; };
layout(std430, binding = 5) readonly buffer CellStart { uint cellStart[]; };
layout(std430, binding = 7) readonly buffer Attraction { float attraction[]; };
uniform uint  uCount;
uniform uvec2 uGrid;
uniform vec2  uCellSize;
uniform vec2  uWorld;
uniform float uAttractionDistSqr;
uniform float uRepulsionDistSqr;
uniform float uRepulsion;
uniform float uCoreDistSqr;
uniform float uStrength;
uniform float uFriction;

const uint  kMaxTypes = 32u;
const int   kRange = 2;
const int   kSpan = 2 * kRange + 1;
const float kMinDistSqr = 1e-8;

vec2 sumRun(uint begin, uint end, vec2 position, uint rowOffset) {
	vec2 acceleration = vec2(0.0);
	for (uint j = begin; j < end; ++j) {
		vec2 delta = stateB[j].xy - position;
		delta -= uWorld * round(delta / uWorld);
		float distSqr = dot(delta, delta);
		if (distSqr <= kMinDistSqr || distSqr > uAttractionDistSqr) continue;
		float force = distSqr < uRepulsionDistSqr
						  ? uRepulsion
						  : attraction[rowOffset + typeB[j]];
		float inverse = inversesqrt(max(distSqr, uCoreDistSqr));
		acceleration += delta * (force * uStrength * inverse * inverse * inverse);
	}
	return acceleration;
}

void main() {
	uint i = gl_GlobalInvocationID.x;
	if (i >= uCount) return;
	vec4  self = stateB[i];
	uint  type = typeB[i];
	uint  rowOffset = type * kMaxTypes;
	ivec2 grid = ivec2(uGrid);
	ivec2 cell = min(ivec2(max(self.xy / uCellSize, vec2(0.0))), grid - 1);

	int  spanX = min(grid.x, kSpan);
	int  spanY = min(grid.y, kSpan);
	int  firstX = grid.x < kSpan ? 0 : cell.x - kRange;
	int  firstY = grid.y < kSpan ? 0 : cell.y - kRange;
	bool singleRun = grid.x >= kSpan && cell.x >= kRange && cell.x + kRange < grid.x;

	vec2 acceleration = vec2(0.0);
	for (int dy = 0; dy < spanY; ++dy) {
		uint rowBase = uint(((firstY + dy + grid.y) % grid.y) * grid.x);
		if (singleRun) {
			acceleration += sumRun(cellStart[rowBase + uint(cell.x - kRange)],
								   cellStart[rowBase + uint(cell.x + kRange + 1)],
								   self.xy, rowOffset);
			continue;
		}
		for (int dx = 0; dx < spanX; ++dx) {
			uint index = rowBase + uint((firstX + dx + grid.x) % grid.x);
			acceleration += sumRun(cellStart[index], cellStart[index + 1u],
								   self.xy, rowOffset);
		}
	}

	vec2 velocity = self.zw * (1.0 - uFriction) + acceleration;
	vec2 position = self.xy + velocity;
	position -= uWorld * floor(position / uWorld);
	stateA[i] = vec4(position, velocity);
	typeA[i] = type;
}
)";

// Instanced quads expanded from gl_VertexID; no vertex buffer needed. Discs
// never shrink below about one pixel so zoomed-out swarms stay visible.
inline constexpr const char *particleVertex =
	R"(layout(std430, binding = 0) readonly buffer StateA { vec4 stateA[]; };
layout(std430, binding = 1) readonly buffer TypeA { uint typeA[]; };
uniform mat4  uMvp;
uniform float uRadius;
uniform float uViewportWidth;
uniform vec4  uPalette[32];
out vec2 vLocal;
out vec4 vColor;

const vec2 kCorners[6] = vec2[](vec2(-1.0, -1.0), vec2(1.0, -1.0),
								vec2(1.0, 1.0), vec2(-1.0, -1.0),
								vec2(1.0, 1.0), vec2(-1.0, 1.0));

void main() {
	vec2  corner = kCorners[gl_VertexID];
	float pixelsPerUnit = abs(uMvp[0][0]) * uViewportWidth * 0.5;
	float radius = max(uRadius, 0.75 / pixelsPerUnit);
	vLocal = corner;
	vColor = uPalette[typeA[gl_InstanceID] % 32u];
	gl_Position = uMvp * vec4(stateA[gl_InstanceID].xy + corner * radius, 0.0, 1.0);
}
)";

inline constexpr const char *particleFragment = R"(in vec2 vLocal;
in vec4 vColor;
out vec4 fragColor;

void main() {
	float dist = length(vLocal);
	float edge = max(fwidth(dist), 1e-4);
	float alpha = clamp((1.0 - dist) / edge + 0.5, 0.0, 1.0);
	if (alpha <= 0.0) discard;
	fragColor = vec4(vColor.rgb, vColor.a * alpha);
}
)";

} // namespace GpuShaders

#endif // GPUSHADERS_HPP
