#ifndef SIMULATIONSETTINGS_HPP
#define SIMULATIONSETTINGS_HPP

#include "AttractionPattern.hpp"
#include "Color.hpp"
#include "Object.hpp"
#include "Vector2.hpp"

#include <array>
#include <cstddef>
#include <functional>
#include <random>
#include <string>
#include <string_view>
#include <vector>

class SimulationSettings : public Object {
  public:
	static constexpr std::size_t _minTypes = 1;
	static constexpr std::size_t _maxTypes = 32;
	static constexpr float		 _minWorldLength = 500.0f;
	static constexpr float		 _maxWorldLength = 100000.0f;
	static constexpr std::size_t _minParticles = 100;
	static constexpr std::size_t _maxParticles = 1000000;

	using Palette = std::array<raylib::Color, _maxTypes>;
	using AttractionTable = std::array<std::array<float, _maxTypes>, _maxTypes>;
	using RadiusListener = std::function<void(float radius)>;

	struct Forces {
		AttractionTable attraction;
		float			attractionDistSqr;
		float			repulsionDistSqr;
		float			repulsionStrength;
		float			coreDistSqr;
		float			strength;
	};

  private:
	std::size_t					  _typeCount;
	Palette						  _palette;
	float						  _radius;
	float						  _attractionDistance;
	float						  _repulsionDistance;
	float						  _friction;
	raylib::Vector2				  _worldSize;
	std::size_t					  _particleCount;
	Forces						  _forces;
	std::vector<RadiusListener>	  _radiusListeners;
	std::mt19937				  _rng;
	AttractionPattern::Kind		  _attractionPattern;
	bool						  _colorByEcosystem;
	AttractionPattern::BlockKinds _ecosystemPatterns;
	AttractionPattern::LinkKinds  _ecosystemLinks;

	static constexpr float _minRadius = 0.5f;
	static constexpr float _maxRadius = 100.0f;

	static constexpr float _defaultRadius = 5.0f;
	static constexpr float _defaultAttractionDistance = 200.0f;
	static constexpr float _defaultRepulsionDistance = 20.0f;
	// Stronger than the strongest attraction (1.0) so particles keep apart.
	static constexpr float _defaultRepulsionStrength = 3.0f;
	static constexpr float _defaultForceStrength = 50.0f;
	static constexpr float _defaultFriction = 0.1f;

	SimulationSettings();
	SimulationSettings &notifyRadiusChanged();
	AttractionPattern	currentPattern();

  public:
	static SimulationSettings &instance();

	SimulationSettings(SimulationSettings &&other) = delete;
	SimulationSettings(const SimulationSettings &other) = delete;
	SimulationSettings &operator=(SimulationSettings &&other) = delete;
	SimulationSettings &operator=(const SimulationSettings &other) = delete;
	~SimulationSettings() noexcept override = default;

	const Forces &getForces() const noexcept;

	std::size_t	  getTypeCount() const noexcept;
	void		  setTypeCount(std::size_t count) noexcept;
	raylib::Color getColor(std::size_t type) const noexcept;
	void		  setColor(std::size_t type, raylib::Color color) noexcept;
	float getAttraction(std::size_t from, std::size_t to) const noexcept;
	void  setAttraction(std::size_t from, std::size_t to, float value) noexcept;
	AttractionPattern::Kind getAttractionPattern() const noexcept;
	void setAttractionPattern(AttractionPattern::Kind pattern);
	void generateAttraction();
	AttractionPattern::Kind
		 getEcosystemPattern(std::size_t block) const noexcept;
	void setEcosystemPattern(std::size_t			 block,
							 AttractionPattern::Kind pattern);
	void regenerateEcosystem(std::size_t block);
	AttractionPattern::Kind getEcosystemLink(std::size_t link) const noexcept;
	void setEcosystemLink(std::size_t link, AttractionPattern::Kind pattern);
	void regenerateLink(std::size_t link);
	bool isColorByEcosystem() const noexcept;
	void setColorByEcosystem(bool enabled) noexcept;

	float getRadius() const noexcept;
	void  setRadius(float radius);
	float getAttractionDistance() const noexcept;
	void  setAttractionDistance(float distance) noexcept;
	float getRepulsionDistance() const noexcept;
	void  setRepulsionDistance(float distance) noexcept;
	float getRepulsionStrength() const noexcept;
	void  setRepulsionStrength(float strength) noexcept;
	float getForceStrength() const noexcept;
	void  setForceStrength(float strength) noexcept;
	float getFriction() const noexcept;
	void  setFriction(float friction) noexcept;
	void  resetForces() noexcept;

	raylib::Vector2 getWorldSize() const noexcept;
	void			setWorldSize(raylib::Vector2 size) noexcept;
	std::size_t		getParticleCount() const noexcept;
	void			setParticleCount(std::size_t count) noexcept;

	SimulationSettings &addRadiusListener(const RadiusListener &listener);

	bool saveToFile(const std::string &path) const;
	bool loadFromFile(const std::string &path);

	std::string_view className() const noexcept override;
};

#endif // SIMULATIONSETTINGS_HPP
