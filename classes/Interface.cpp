#include "Interface.hpp"

#include "PanelBuilder.hpp"
#include "TabBar.hpp"

Interface::Interface(World &world, CameraController &camera,
					 SimulationSettings &settings, DisplaySettings &display,
					 std::size_t spawnCount)
	: _world(world), _camera(camera), _settings(settings), _display(display),
	  _panel("Settings (Tab)", raylib::Vector2(10, 40)), _debugView(false),
	  _spawnCount(spawnCount), _rightPressPosition(raylib::Vector2::Zero()) {
	buildSettingsPanel();
	buildContextMenu();
}

Interface &Interface::buildSettingsPanel() {
	const std::vector<std::string> tabs = {"Particles", "Forces", "World",
										   "Table", "Display"};
	_panel.add<TabBar>(tabs, [this](std::size_t index) { showPage(index); });
	buildParticlesPage(addPage());
	buildForcesPage(addPage());
	buildWorldPage(addPage());
	buildTablePage(addPage());
	buildDisplayPage(addPage());
	return showPage(0);
}

FlexBox &Interface::addPage() {
	FlexBox &page = _panel.add<FlexBox>("", raylib::Vector2::Zero(),
										FlexBox::Direction::Column, 0.0f);
	_pages.push_back(&page);
	return page;
}

Interface &Interface::showPage(std::size_t index) {
	_focus.releaseAll();
	for (std::size_t i = 0; i < _pages.size(); ++i)
		_pages[i]->setVisible(i == index);
	_panel.layout();
	return *this;
}

Interface &Interface::buildParticlesPage(FlexBox &page) {
	PanelBuilder(page, _settings)
		.slider(
			"Particle types", 1, SimulationSettings::_maxTypes, 1,
			[this] { return static_cast<float>(_settings.getTypeCount()); },
			[this](float value) {
				_settings.setTypeCount(static_cast<std::size_t>(value));
			})
		.setting("Particle size", 1, 50, 0.5f, &SimulationSettings::getRadius,
				 &SimulationSettings::setRadius)
		.slider(
			"Particle count", 100, 20000, 100,
			[this] { return static_cast<float>(_spawnCount); },
			[this](float value) {
				_spawnCount = static_cast<std::size_t>(value);
			})
		.button("Respawn particles", [this] { respawn(); });
	return *this;
}

Interface &Interface::buildForcesPage(FlexBox &page) {
	PanelBuilder(page, _settings)
		.setting("Force strength", 0, 500, 1,
				 &SimulationSettings::getForceStrength,
				 &SimulationSettings::setForceStrength)
		.setting("Attraction range", 0, 500, 1,
				 &SimulationSettings::getAttractionDistance,
				 &SimulationSettings::setAttractionDistance)
		.minimumFollowsRadius()
		.setting("Repulsion range", 0, 100, 1,
				 &SimulationSettings::getRepulsionDistance,
				 &SimulationSettings::setRepulsionDistance)
		.minimumFollowsRadius()
		.setting("Repulsion strength", 0, 10, 0.1f,
				 &SimulationSettings::getRepulsionStrength,
				 &SimulationSettings::setRepulsionStrength)
		.setting("Friction", 0, 1, 0.01f, &SimulationSettings::getFriction,
				 &SimulationSettings::setFriction);
	return *this;
}

Interface &Interface::buildWorldPage(FlexBox &page) {
	PanelBuilder(page, _settings)
		.slider(
			"World width", 500, 10000, 100,
			[this] { return _world.getSize().x; },
			[this](float value) {
				_world.setSize(raylib::Vector2(value, _world.getSize().y));
			})
		.slider(
			"World height", 500, 10000, 100,
			[this] { return _world.getSize().y; },
			[this](float value) {
				_world.setSize(raylib::Vector2(_world.getSize().x, value));
			})
		.button("Fit camera to world",
				[this] { _camera.fitTo(_world.getSize()); })
		.button("Toggle debug view (F3)", [this] { toggleDebugView(); })
		.button("Save settings", [this] { saveSettings(); })
		.button("Load settings", [this] { loadSettings(); });
	return *this;
}

Interface &Interface::buildTablePage(FlexBox &page) {
	PanelBuilder(page, _settings)
		.attractionMatrix()
		.button("Randomize attraction",
				[this] { _settings.randomizeAttraction(); });
	return *this;
}

Interface &Interface::buildDisplayPage(FlexBox &page) {
	PanelBuilder(page, _settings)
		.dropdown(
			"Resolution", DisplaySettings::availableResolutionNames(),
			[this] { return _display.getResolutionIndex(); },
			[this](std::size_t index) {
				_display.setResolution(index);
				_display.setFullscreen(false);
				applyDisplay();
			})
		.labelButton(
			[this] {
				return std::string("Fullscreen: ") +
					   (_display.isFullscreen() ? "On" : "Off");
			},
			[this] {
				_display.setFullscreen(!_display.isFullscreen());
				applyDisplay();
			})
		.slider(
			"FPS limit (0 = off)", 0, 240, 10,
			[this] { return _display.getFpsLimit(); },
			[this](float value) {
				_display.setFpsLimit(value);
				SetTargetFPS(static_cast<int>(_display.getFpsLimit()));
			})
		.button("Save display", [this] { saveDisplay(); })
		.button("Load display", [this] { loadDisplay(); });
	return *this;
}

Interface &Interface::buildContextMenu() {
	_menu.addItem("Randomize attraction",
				  [this] { _settings.randomizeAttraction(); });
	_menu.addItem("Respawn particles", [this] { respawn(); });
	_menu.addItem("Toggle debug view", [this] { toggleDebugView(); });
	_menu.addItem("Show / hide settings", [this] { toggleSettings(); });
	_menu.addItem("Fit camera to world",
				  [this] { _camera.fitTo(_world.getSize()); });
	_menu.addItem("Save settings", [this] { saveSettings(); });
	_menu.addItem("Load settings", [this] { loadSettings(); });
	return *this;
}

bool Interface::update() {
	const raylib::Vector2 mouse = GetMousePosition();
	bool				  mouseOverUI = _menu.update(mouse, _focus);
	if (!mouseOverUI) mouseOverUI = _panel.update(mouse, _focus);
	if (_focus.isMouseCaptured()) mouseOverUI = true;
	if (!mouseOverUI && rightClicked(mouse)) _menu.open(mouse);
	if (!isTyping()) handleShortcuts();
	return mouseOverUI;
}

const Interface &Interface::draw() const {
	_panel.draw();
	_panel.drawOverlay();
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

Interface &Interface::saveSettings() {
	if (_settings.saveToFile(_settingsPath))
		TraceLog(LOG_INFO, "Settings saved to %s", _settingsPath);
	else
		TraceLog(LOG_WARNING, "Could not save settings to %s", _settingsPath);
	return *this;
}

Interface &Interface::loadSettings() {
	if (_settings.loadFromFile(_settingsPath))
		TraceLog(LOG_INFO, "Settings loaded from %s", _settingsPath);
	else
		TraceLog(LOG_WARNING, "Could not load settings from %s", _settingsPath);
	return *this;
}

Interface &Interface::saveDisplay() {
	if (_display.saveToFile(_displayPath))
		TraceLog(LOG_INFO, "Display saved to %s", _displayPath);
	else
		TraceLog(LOG_WARNING, "Could not save display to %s", _displayPath);
	return *this;
}

Interface &Interface::loadDisplay() {
	if (!_display.loadFromFile(_displayPath)) {
		TraceLog(LOG_WARNING, "Could not load display from %s", _displayPath);
		return *this;
	}
	TraceLog(LOG_INFO, "Display loaded from %s", _displayPath);
	return applyDisplay();
}

Interface &Interface::applyDisplay() {
	_focus.releaseAll();
	_display.apply();
	return *this;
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
	_panel.setVisible(!_panel.isVisible());
	return *this;
}

std::string_view Interface::className() const noexcept {
	return "Interface";
}
