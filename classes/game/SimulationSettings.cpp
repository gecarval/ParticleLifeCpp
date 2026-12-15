#include "SimulationSettings.hpp"

#include "json.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>

using Json = nlohmann::json;

static_assert(AttractionPattern::_maxTypes == SimulationSettings::_maxTypes,
			  "Patterns must fill the whole attraction table");

static SimulationSettings::Palette makeDefaultPalette() {
	SimulationSettings::Palette palette{};
	for (std::size_t i = 0; i < palette.size(); ++i) {
		const float hue = std::fmod(static_cast<float>(i) * 137.508f, 360.0f);
		palette[i] = raylib::Color(::ColorFromHSV(hue, 0.85f, 0.95f));
	}
	return palette;
}

// One hue family per ecosystem block, so each block reads as one group.
static SimulationSettings::Palette makeEcosystemPalette(std::size_t types) {
	static constexpr float		familySpread = 40.0f;
	SimulationSettings::Palette palette = makeDefaultPalette();
	const std::size_t			size = AttractionPattern::ecosystemSize(types);
	for (std::size_t type = 0; type < types; ++type) {
		const std::size_t block = type / size;
		const float		  shade = size > 1 ? static_cast<float>(type % size) /
												 static_cast<float>(size - 1)
										   : 0.5f;
		const float		  hue = 90.0f * static_cast<float>(block) +
								familySpread * (shade - 0.5f) + 360.0f;
		const float		  value = type % 2 == 0 ? 0.95f : 0.75f;
		palette[type] =
			raylib::Color(::ColorFromHSV(std::fmod(hue, 360.0f), 0.85f, value));
	}
	return palette;
}

// Patterns are saved by name; unknown names keep the current choice.
template <std::size_t Count>
static Json
patternNames(const std::array<AttractionPattern::Kind, Count> &kinds,
			 const std::vector<std::string>					  &names) {
	Json list = Json::array();
	for (AttractionPattern::Kind kind : kinds) list.push_back(names[kind]);
	return list;
}

template <std::size_t Count>
static void loadPatternNames(const Json									&saved,
							 std::array<AttractionPattern::Kind, Count> &kinds,
							 const std::vector<std::string> &names) {
	if (!saved.is_array()) return;
	for (std::size_t i = 0; i < Count && i < saved.size(); ++i) {
		const auto found =
			std::find(names.begin(), names.end(), saved[i].get<std::string>());
		if (found != names.end())
			kinds[i] =
				static_cast<AttractionPattern::Kind>(found - names.begin());
	}
}

static Json colorToJson(raylib::Color color) {
	return Json::array({color.r, color.g, color.b, color.a});
}

static raylib::Color colorFromJson(const Json &value, raylib::Color fallback) {
	if (!value.is_array() || value.size() != 4) return fallback;
	return raylib::Color(
		value[0].get<unsigned char>(), value[1].get<unsigned char>(),
		value[2].get<unsigned char>(), value[3].get<unsigned char>());
}

SimulationSettings::SimulationSettings()
	: _typeCount(4), _palette(makeDefaultPalette()), _radius(_defaultRadius),
	  _attractionDistance(_defaultAttractionDistance),
	  _repulsionDistance(_defaultRepulsionDistance),
	  _friction(_defaultFriction), _worldSize(4000.0f, 3000.0f),
	  _particleCount(2000), _forces(), _rng(std::random_device{}()),
	  _attractionPattern(AttractionPattern::Random), _colorByEcosystem(false),
	  _ecosystemPatterns(AttractionPattern::anyShapeBlocks()),
	  _ecosystemLinks(AttractionPattern::separateLinks()) {
	_forces.attractionDistSqr = _attractionDistance * _attractionDistance;
	_forces.repulsionDistSqr = _repulsionDistance * _repulsionDistance;
	_forces.repulsionStrength = _defaultRepulsionStrength;
	_forces.coreDistSqr = _radius * _radius;
	_forces.strength = _defaultForceStrength;
	generateAttraction();
}

SimulationSettings &SimulationSettings::instance() {
	static SimulationSettings settings;
	return settings;
}

const SimulationSettings::Forces &
SimulationSettings::getForces() const noexcept {
	return _forces;
}

std::size_t SimulationSettings::getTypeCount() const noexcept {
	return _typeCount;
}

void SimulationSettings::setTypeCount(std::size_t count) noexcept {
	_typeCount = std::clamp(count, _minTypes, _maxTypes);
	if (_colorByEcosystem) _palette = makeEcosystemPalette(_typeCount);
}

raylib::Color SimulationSettings::getColor(std::size_t type) const noexcept {
	return _palette[type % _maxTypes];
}

void SimulationSettings::setColor(std::size_t	type,
								  raylib::Color color) noexcept {
	if (type < _maxTypes) _palette[type] = color;
}

float SimulationSettings::getAttraction(std::size_t from,
										std::size_t to) const noexcept {
	if (from >= _maxTypes || to >= _maxTypes) return 0.0f;
	return _forces.attraction[from][to];
}

void SimulationSettings::setAttraction(std::size_t from, std::size_t to,
									   float value) noexcept {
	if (from < _maxTypes && to < _maxTypes)
		_forces.attraction[from][to] = value;
}

bool SimulationSettings::isColorByEcosystem() const noexcept {
	return _colorByEcosystem;
}

void SimulationSettings::setColorByEcosystem(bool enabled) noexcept {
	_colorByEcosystem = enabled;
	_palette =
		enabled ? makeEcosystemPalette(_typeCount) : makeDefaultPalette();
}

AttractionPattern::Kind
SimulationSettings::getAttractionPattern() const noexcept {
	return _attractionPattern;
}

void SimulationSettings::setAttractionPattern(AttractionPattern::Kind pattern) {
	_attractionPattern = pattern < AttractionPattern::KindCount
							 ? pattern
							 : AttractionPattern::Random;
	generateAttraction();
}

AttractionPattern SimulationSettings::currentPattern() {
	return AttractionPattern(_attractionPattern, _typeCount, _rng,
							 _ecosystemPatterns, _ecosystemLinks);
}

// Types past the current count stay random, ready if the count grows.
void SimulationSettings::generateAttraction() {
	std::uniform_real_distribution<float> random(-1.0f, 1.0f);
	for (auto &row : _forces.attraction)
		for (float &value : row) value = random(_rng);
	currentPattern().fill(_forces.attraction);
}

AttractionPattern::Kind
SimulationSettings::getEcosystemPattern(std::size_t block) const noexcept {
	return block < _ecosystemPatterns.size() ? _ecosystemPatterns[block]
											 : AttractionPattern::_anyShape;
}

void SimulationSettings::setEcosystemPattern(std::size_t			 block,
											 AttractionPattern::Kind pattern) {
	if (block >= _ecosystemPatterns.size()) return;
	_ecosystemPatterns[block] = pattern < AttractionPattern::KindCount
									? pattern
									: AttractionPattern::_anyShape;
	regenerateEcosystem(block);
}

// Rolls one ecosystem again with its current pattern.
void SimulationSettings::regenerateEcosystem(std::size_t block) {
	if (_attractionPattern == AttractionPattern::Ecosystems)
		currentPattern().fillEcosystem(_forces.attraction, block);
}

AttractionPattern::Kind
SimulationSettings::getEcosystemLink(std::size_t link) const noexcept {
	return link < _ecosystemLinks.size() ? _ecosystemLinks[link]
										 : AttractionPattern::_separate;
}

void SimulationSettings::setEcosystemLink(std::size_t			  link,
										  AttractionPattern::Kind pattern) {
	if (link >= _ecosystemLinks.size()) return;
	_ecosystemLinks[link] = pattern <= AttractionPattern::_separate
								? pattern
								: AttractionPattern::_separate;
	regenerateLink(link);
}

// Rolls the cells between two ecosystems again with their current link.
void SimulationSettings::regenerateLink(std::size_t link) {
	if (_attractionPattern == AttractionPattern::Ecosystems)
		currentPattern().fillLink(_forces.attraction, link);
}

float SimulationSettings::getRadius() const noexcept {
	return _radius;
}

void SimulationSettings::setRadius(float radius) {
	_radius = std::clamp(radius, _minRadius, _maxRadius);
	_forces.coreDistSqr = _radius * _radius;
	if (_attractionDistance < _radius) setAttractionDistance(_radius);
	if (_repulsionDistance < _radius) setRepulsionDistance(_radius);
	notifyRadiusChanged();
}

float SimulationSettings::getAttractionDistance() const noexcept {
	return _attractionDistance;
}

void SimulationSettings::setAttractionDistance(float distance) noexcept {
	_attractionDistance = std::max(distance, _radius);
	_forces.attractionDistSqr = _attractionDistance * _attractionDistance;
}

float SimulationSettings::getRepulsionDistance() const noexcept {
	return _repulsionDistance;
}

void SimulationSettings::setRepulsionDistance(float distance) noexcept {
	_repulsionDistance = std::max(distance, _radius);
	_forces.repulsionDistSqr = _repulsionDistance * _repulsionDistance;
}

float SimulationSettings::getRepulsionStrength() const noexcept {
	return _forces.repulsionStrength;
}

void SimulationSettings::setRepulsionStrength(float strength) noexcept {
	_forces.repulsionStrength = strength;
}

float SimulationSettings::getForceStrength() const noexcept {
	return _forces.strength;
}

void SimulationSettings::setForceStrength(float strength) noexcept {
	_forces.strength = std::max(strength, 0.0f);
}

float SimulationSettings::getFriction() const noexcept {
	return _friction;
}

void SimulationSettings::setFriction(float friction) noexcept {
	_friction = std::clamp(friction, 0.0f, 1.0f);
}

raylib::Vector2 SimulationSettings::getWorldSize() const noexcept {
	return _worldSize;
}

void SimulationSettings::setWorldSize(raylib::Vector2 size) noexcept {
	_worldSize.x = std::clamp(size.x, _minWorldLength, _maxWorldLength);
	_worldSize.y = std::clamp(size.y, _minWorldLength, _maxWorldLength);
}

std::size_t SimulationSettings::getParticleCount() const noexcept {
	return _particleCount;
}

void SimulationSettings::setParticleCount(std::size_t count) noexcept {
	_particleCount = std::clamp(count, _minParticles, _maxParticles);
}

void SimulationSettings::resetForces() noexcept {
	setAttractionDistance(_defaultAttractionDistance);
	setRepulsionDistance(_defaultRepulsionDistance);
	setRepulsionStrength(_defaultRepulsionStrength);
	setForceStrength(_defaultForceStrength);
	setFriction(_defaultFriction);
}

SimulationSettings &
SimulationSettings::addRadiusListener(const RadiusListener &listener) {
	if (listener) _radiusListeners.push_back(listener);
	return *this;
}

SimulationSettings &SimulationSettings::notifyRadiusChanged() {
	for (const RadiusListener &listener : _radiusListeners) listener(_radius);
	return *this;
}

bool SimulationSettings::saveToFile(const std::string &path) const {
	Json json;
	json["typeCount"] = _typeCount;
	json["radius"] = _radius;
	json["attractionDistance"] = _attractionDistance;
	json["repulsionDistance"] = _repulsionDistance;
	json["repulsionStrength"] = _forces.repulsionStrength;
	json["forceStrength"] = _forces.strength;
	json["friction"] = _friction;
	json["worldSize"] = Json::array({_worldSize.x, _worldSize.y});
	json["particleCount"] = _particleCount;
	json["attraction"] = _forces.attraction;
	json["attractionPattern"] = AttractionPattern::names()[_attractionPattern];
	json["colorByEcosystem"] = _colorByEcosystem;
	json["ecosystemPatterns"] =
		patternNames(_ecosystemPatterns, AttractionPattern::blockNames());
	json["ecosystemLinks"] =
		patternNames(_ecosystemLinks, AttractionPattern::linkNames());
	json["palette"] = Json::array();
	for (const raylib::Color &color : _palette)
		json["palette"].push_back(colorToJson(color));

	std::ofstream file(path);
	if (!file) return false;
	file << json.dump(2) << '\n';
	return static_cast<bool>(file);
}

bool SimulationSettings::loadFromFile(const std::string &path) {
	std::ifstream file(path);
	if (!file) return false;
	try {
		const Json json = Json::parse(file);
		setRadius(json.value("radius", _radius));
		setTypeCount(json.value("typeCount", _typeCount));
		setAttractionDistance(
			json.value("attractionDistance", _attractionDistance));
		setRepulsionDistance(
			json.value("repulsionDistance", _repulsionDistance));
		setRepulsionStrength(
			json.value("repulsionStrength", _forces.repulsionStrength));
		setForceStrength(json.value("forceStrength", _forces.strength));
		setFriction(json.value("friction", _friction));
		setParticleCount(json.value("particleCount", _particleCount));
		if (json.contains("worldSize") && json["worldSize"].size() == 2)
			setWorldSize(raylib::Vector2(json["worldSize"][0].get<float>(),
										 json["worldSize"][1].get<float>()));
		const auto &patterns = AttractionPattern::names();
		const auto	pattern =
			std::find(patterns.begin(), patterns.end(),
					  json.value("attractionPattern", std::string()));
		if (pattern != patterns.end())
			_attractionPattern = static_cast<AttractionPattern::Kind>(
				pattern - patterns.begin());
		_colorByEcosystem = json.value("colorByEcosystem", _colorByEcosystem);
		loadPatternNames(json.value("ecosystemPatterns", Json()),
						 _ecosystemPatterns, AttractionPattern::blockNames());
		loadPatternNames(json.value("ecosystemLinks", Json()), _ecosystemLinks,
						 AttractionPattern::linkNames());
		if (json.contains("attraction"))
			_forces.attraction = json["attraction"].get<AttractionTable>();
		if (json.contains("palette"))
			for (std::size_t i = 0; i < _maxTypes && i < json["palette"].size();
				 ++i)
				_palette[i] = colorFromJson(json["palette"][i], _palette[i]);
	} catch (const Json::exception &) {
		return false;
	}
	return true;
}

std::string_view SimulationSettings::className() const noexcept {
	return "SimulationSettings";
}
