#include "Interface.hpp"

#include "Button.hpp"
#include "Particle.hpp"
#include "Slider.hpp"

Interface::Interface(World &world, CameraController &camera,
					 std::size_t spawnCount)
	: _world(world), _camera(camera),
	  _settings("Settings (Tab)", raylib::Vector2(10, 40)), _debugView(false),
	  _spawnCount(spawnCount), _rightPressPosition(raylib::Vector2::Zero()),
	  _attractionSlider(nullptr), _repulsionSlider(nullptr) {
	buildSettingsPanel();
	buildContextMenu();
}

Interface &Interface::buildSettingsPanel() {
	_settings.add<Slider>(
		"Colors", 1, Particle::_maxColors, 1,
		[] { return static_cast<float>(Particle::getNumColors()); },
		[](float value) {
			Particle::setNumColors(static_cast<std::size_t>(value));
		});
	_settings.add<Slider>(
		"Particle radius", 1, 50, 0.5f, [] { return Particle::getRadius(); },
		[this](float value) {
			Particle::setRadius(value);
			_attractionSlider->setMin(Particle::getRadius());
			_repulsionSlider->setMin(Particle::getRadius());
		});
	_attractionSlider = &_settings.add<Slider>(
		"Attraction radius", Particle::getRadius(), 500, 1,
		[] { return Particle::getAttractionDistance(); },
		[](float value) { Particle::setAttractionDistance(value); });
	_repulsionSlider = &_settings.add<Slider>(
		"Repulsion distance", Particle::getRadius(), 100, 1,
		[] { return Particle::getRepulsionDistance(); },
		[](float value) { Particle::setRepulsionDistance(value); });
	_settings.add<Slider>(
		"Repulsion force", 0, 10, 0.1f,
		[] { return Particle::getRepulsionForce(); },
		[](float value) { Particle::setRepulsionForce(value); });
	_settings.add<Slider>(
		"Force scale", 0, 500, 1, [] { return Particle::getForceScale(); },
		[](float value) { Particle::setForceScale(value); });
	_settings.add<Slider>(
		"Friction", 0, 1, 0.01f, [this] { return _world.getFriction(); },
		[this](float value) { _world.setFriction(value); });
	_settings.add<Slider>(
		"World width", 500, 10000, 100, [this] { return _world.getSize().x; },
		[this](float value) {
			_world.setSize(raylib::Vector2(value, _world.getSize().y));
		});
	_settings.add<Slider>(
		"World height", 500, 10000, 100, [this] { return _world.getSize().y; },
		[this](float value) {
			_world.setSize(raylib::Vector2(_world.getSize().x, value));
		});
	_settings.add<Slider>(
		"Particles (on respawn)", 100, 20000, 100,
		[this] { return static_cast<float>(_spawnCount); },
		[this](float value) { _spawnCount = static_cast<std::size_t>(value); });

	_settings.add<Button>("Randomize attraction",
						  [] { Particle::randomizeAttraction(); });
	_settings.add<Button>("Respawn particles", [this] { respawn(); });
	_settings.add<Button>("Toggle debug view (F3)",
						  [this] { toggleDebugView(); });
	return *this;
}

Interface &Interface::buildContextMenu() {
	_menu.addItem("Randomize attraction",
				  [] { Particle::randomizeAttraction(); });
	_menu.addItem("Respawn particles", [this] { respawn(); });
	_menu.addItem("Toggle debug view", [this] { toggleDebugView(); });
	_menu.addItem("Show / hide settings", [this] { toggleSettings(); });
	_menu.addItem("Fit camera to world",
				  [this] { _camera.fitTo(_world.getSize()); });
	return *this;
}

bool Interface::update() {
	const raylib::Vector2 mouse = GetMousePosition();
	bool				  mouseOverUI = _menu.update(mouse);
	if (!mouseOverUI) mouseOverUI = _settings.update(mouse);
	if (!mouseOverUI && rightClicked(mouse)) _menu.open(mouse);
	if (!isTyping()) handleShortcuts();
	return mouseOverUI;
}

const Interface &Interface::draw() const {
	_settings.draw();
	_menu.draw();
	DrawFPS(10, 10);
	return *this;
}

bool Interface::isDebugView() const noexcept {
	return _debugView;
}

bool Interface::isTyping() const noexcept {
	return _settings.isTyping();
}

Interface &Interface::handleShortcuts() {
	if (IsKeyPressed(KEY_TAB)) toggleSettings();
	if (IsKeyPressed(KEY_F3)) toggleDebugView();
	return *this;
}

bool Interface::rightClicked(raylib::Vector2 mouse) {
	if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) _rightPressPosition = mouse;
	if (!IsMouseButtonReleased(MOUSE_BUTTON_RIGHT)) return false;
	return mouse.Distance(_rightPressPosition) <= _rightClickMaxDrag;
}

Interface &Interface::respawn() {
	_world.clear().spawn(_spawnCount);
	return *this;
}

Interface &Interface::toggleDebugView() noexcept {
	_debugView = !_debugView;
	return *this;
}

Interface &Interface::toggleSettings() noexcept {
	_settings.setVisible(!_settings.isVisible());
	return *this;
}

std::string_view Interface::className() const noexcept {
	return "Interface";
}
