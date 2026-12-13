#ifndef PARTICLE_HPP
#define PARTICLE_HPP

#include "Color.hpp"
#include "ParticleSprites.hpp"
#include "Vector2.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

class Particle {
  public:
	static constexpr std::size_t _minColors = 1;
	static constexpr std::size_t _maxColors = 32;

	using Palette = std::array<raylib::Color, _maxColors>;
	using AttractionTable =
		std::array<std::array<float, _maxColors>, _maxColors>;

  private:
	raylib::Vector2		   _pos;
	raylib::Vector2		   _vel;
	raylib::Vector2		   _acc;
	std::uint8_t		   _type;
	static constexpr float _minDistSqr = 1e-8f;
	static constexpr float _minRadius = 0.5f;
	static constexpr float _maxRadius = 100.0f;

	static std::size_t	   _numColors;
	static Palette		   _palette;
	static AttractionTable _attractionTable;
	static float		   _radius;
	static float		   _coreDistSqr;
	static float		   _repulsionDistance;
	static float		   _repulsionDistSqr;
	static float		   _repulsionForce;
	static float		   _attractionRange;
	static float		   _attractionDistSqr;
	static float		   _forceScale;

	static bool	 isInsideAttractionRadius(float distSqr) noexcept;
	static float scaledInverseDistanceCubed(float distSqr) noexcept;
	static void	 updateRadiusDependents() noexcept;

  public:
	Particle(raylib::Vector2 pos = raylib::Vector2::Zero(),
			 raylib::Vector2 vel = raylib::Vector2::Zero(),
			 raylib::Vector2 acc = raylib::Vector2::Zero(),
			 std::uint8_t	 type = 0) noexcept;
	Particle(Particle &&other) noexcept = default;
	Particle(const Particle &other) noexcept = default;
	Particle &operator=(Particle &&other) noexcept = default;
	Particle &operator=(const Particle &other) noexcept = default;
	~Particle() noexcept = default;

	float			getAttractionForce(const Particle &other) const noexcept;
	float			getAttractionForce(const Particle &other,
									   const float	   distSqr) const noexcept;
	Particle	   &attract(const Particle &other) noexcept;
	Particle	   &attract(const Particle &other, raylib::Vector2 direction,
							float distSqr) noexcept;
	Particle	   &attractMutually(Particle &other) noexcept;
	Particle	   &applyFriction(const float strength = 0.1f) noexcept;
	Particle	   &update() noexcept;
	const Particle &draw(const ParticleSprites &sprites) const noexcept;
	Particle	   &wrap(raylib::Vector2 size) noexcept;
	raylib::Vector2 getPosition() const noexcept;

	static std::size_t	 getNumColors() noexcept;
	static void			 setNumColors(std::size_t count) noexcept;
	static raylib::Color getColor(std::size_t index) noexcept;
	static void	 setColor(std::size_t index, raylib::Color color) noexcept;
	static float getAttraction(std::size_t from, std::size_t to) noexcept;
	static void	 setAttraction(std::size_t from, std::size_t to,
							   float value) noexcept;
	static void	 randomizeAttraction(float min = -1.0f,
									 float max = 1.0f) noexcept;
	static float getRepulsionDistance() noexcept;
	static void	 setRepulsionDistance(float distance) noexcept;
	static float getRepulsionForce() noexcept;
	static void	 setRepulsionForce(float force) noexcept;
	static float getRadius() noexcept;
	static void	 setRadius(float radius) noexcept;
	static float getAttractionRange() noexcept;
	static void	 setAttractionRange(float radii) noexcept;
	static float getAttractionDistance() noexcept;
	static float getForceScale() noexcept;
	static void	 setForceScale(float scale) noexcept;
};

#endif // PARTICLE_HPP
