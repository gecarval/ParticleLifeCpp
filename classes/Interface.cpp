#include "Interface.hpp"

#include "AttractionMatrix.hpp"
#include "Button.hpp"
#include "Particle.hpp"
#include "Slider.hpp"
#include "TabBar.hpp"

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
	const std::vector<std::string> tabs = {"Particles", "Forces", "World",
										   "Table"};
	_settings.add<TabBar>(tabs, [this](std::size_t index) { showPage(index); });
	buildParticlesPage(addPage());
	buildForcesPage(addPage());
	buildWorldPage(addPage());
	buildTablePage(addPage());
	return showPage(0);
}

FlexBox &Interface::addPage() {
	FlexBox &page = _settings.add<FlexBox>("", raylib::Vector2::Zero(),
										   FlexBox::Direction::Column, 0.0f);
	_pages.push_back(&page);
	return page;
}

Interface &Interface::showPage(std::size_t index) {
	_focus.releaseAll();
	for (std::size_t i = 0; i < _pages.size(); ++i)
		_pages[i]->setVisible(i == index);
	_settings.layout();
	return *this;
}

Interface &Interface::buildParticlesPage(FlexBox &page) {
	page.add<Slider>(
		"Particle types", 1, Particle::_maxColors, 1,
		[] { return static_cast<float>(Particle::getNumColors()); },
		[](float value) {
			Particle::setNumColors(static_cast<std::size_t>(value));
		});
	page.add<Slider>(
		"Particle size", 1, 50, 0.5f, [] { return Particle::getRadius(); },
		[this](float value) {
			Particle::setRadius(value);
			_attractionSlider->setMin(Particle::getRadius());
			_repulsionSlider->setMin(Particle::getRadius());
		});
	page.add<Slider>(
		"Particle count", 100, 20000, 100,
		[this] { return static_cast<float>(_spawnCount); },
		[this](float value) { _spawnCount = static_cast<std::size_t>(value); });
	page.add<Button>("Respawn particles", [this] { respawn(); });
	return *this;
}

Interface &Interface::buildForcesPage(FlexBox &page) {
	page.add<Slider>(
		"Force strength", 0, 500, 1, [] { return Particle::getForceScale(); },
		[](float value) { Particle::setForceScale(value); });
	_attractionSlider = &page.add<Slider>(
		"Attraction range", Particle::getRadius(), 500, 1,
		[] { return Particle::getAttractionDistance(); },
		[](float value) { Particle::setAttractionDistance(value); });
	_repulsionSlider = &page.add<Slider>(
		"Repulsion range", Particle::getRadius(), 100, 1,
		[] { return Particle::getRepulsionDistance(); },
		[](float value) { Particle::setRepulsionDistance(value); });
	page.add<Slider>(
		"Repulsion strength", 0, 10, 0.1f,
		[] { return Particle::getRepulsionForce(); },
		[](float value) { Particle::setRepulsionForce(value); });
	page.add<Slider>(
		"Friction", 0, 1, 0.01f, [this] { return _world.getFriction(); },
		[this](float value) { _world.setFriction(value); });
	return *this;
}

Interface &Interface::buildWorldPage(FlexBox &page) {
	page.add<Slider>(
		"World width", 500, 10000, 100, [this] { return _world.getSize().x; },
		[this](float value) {
			_world.setSize(raylib::Vector2(value, _world.getSize().y));
		});
	page.add<Slider>(
		"World height", 500, 10000, 100, [this] { return _world.getSize().y; },
		[this](float value) {
			_world.setSize(raylib::Vector2(_world.getSize().x, value));
		});
	page.add<Button>("Fit camera to world",
					 [this] { _camera.fitTo(_world.getSize()); });
	page.add<Button>("Toggle debug view (F3)", [this] { toggleDebugView(); });
	return *this;
}

Interface &Interface::buildTablePage(FlexBox &page) {
	page.add<AttractionMatrix>();
	page.add<Button>("Randomize attraction",
					 [] { Particle::randomizeAttraction(); });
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
	bool				  mouseOverUI = _menu.update(mouse, _focus);
	if (!mouseOverUI) mouseOverUI = _settings.update(mouse, _focus);
	if (_focus.isMouseCaptured()) mouseOverUI = true;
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
	return _focus.isKeyboardCaptured();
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
	_focus.releaseAll();
	_settings.setVisible(!_settings.isVisible());
	return *this;
}

std::string_view Interface::className() const noexcept {
	return "Interface";
}
