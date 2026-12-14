#include "Interface.hpp"

#include "Button.hpp"
#include "Dropdown.hpp"
#include "PanelBuilder.hpp"
#include "TabBar.hpp"

Interface::Interface(World &world, CameraController &camera,
					 SimulationSettings &settings, DisplaySettings &display)
	: _world(world), _camera(camera), _settings(settings), _display(display),
	  _panel("Settings (Tab)", raylib::Vector2(10, 40)),
	  _rightPressPosition(raylib::Vector2::Zero()), _ecosystemChoices(nullptr) {
	buildSettingsPanel();
	buildContextMenu();
	_panel.setScale(_display.getUiScale());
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
			"Particle count", SimulationSettings::_minParticles,
			SimulationSettings::_maxParticles, 100,
			[this] { return static_cast<float>(_settings.getParticleCount()); },
			[this](float value) {
				_settings.setParticleCount(static_cast<std::size_t>(value));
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
				 &SimulationSettings::setFriction)
		.button("Reset forces", [this] { _settings.resetForces(); });
	return *this;
}

Interface &Interface::buildWorldPage(FlexBox &page) {
	PanelBuilder(page, _settings)
		.slider(
			"World width", SimulationSettings::_minWorldLength,
			SimulationSettings::_maxWorldLength, 100,
			[this] { return _settings.getWorldSize().x; },
			[this](float value) {
				_settings.setWorldSize(
					raylib::Vector2(value, _settings.getWorldSize().y));
				_world.setSize(_settings.getWorldSize());
			})
		.slider(
			"World height", SimulationSettings::_minWorldLength,
			SimulationSettings::_maxWorldLength, 100,
			[this] { return _settings.getWorldSize().y; },
			[this](float value) {
				_settings.setWorldSize(
					raylib::Vector2(_settings.getWorldSize().x, value));
				_world.setSize(_settings.getWorldSize());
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
		.dropdown(
			"Pattern", AttractionPattern::names(),
			[this] { return _settings.getAttractionPattern(); },
			[this](std::size_t index) {
				_settings.setAttractionPattern(
					static_cast<AttractionPattern::Kind>(index));
				showEcosystemChoices();
			});
	buildEcosystemChoices(page);
	PanelBuilder(page, _settings)
		.button("Generate again", [this] { _settings.generateAttraction(); })
		.labelButton(
			[this] {
				return std::string("Colours: ") +
					   (_settings.isColorByEcosystem() ? "By ecosystem"
													   : "Default");
			},
			[this] {
				_settings.setColorByEcosystem(!_settings.isColorByEcosystem());
			});
	return *this;
}

namespace {
struct EcosystemChoice {
	std::string						label;
	const std::vector<std::string> &options;
	Dropdown::Getter				getSelected;
	Dropdown::Setter				onSelect;
	std::function<void()>			regenerate;
};
} // namespace

static FlexBox &addRow(FlexBox &group) {
	return group.add<FlexBox>("", raylib::Vector2::Zero(),
							  FlexBox::Direction::Row, 0.0f);
}

// Two half-width choices per row, each with its Regenerate button below.
static void addInRows(FlexBox							 &group,
					  const std::vector<EcosystemChoice> &choices) {
	static constexpr raylib::Vector2 dropdownSize(116.0f, 44.0f);
	static constexpr raylib::Vector2 buttonSize(116.0f, 28.0f);
	for (std::size_t first = 0; first < choices.size(); first += 2) {
		FlexBox &dropdowns = addRow(group);
		FlexBox &buttons = addRow(group);
		for (std::size_t i = first; i < std::min(first + 2, choices.size());
			 ++i) {
			dropdowns.add<Dropdown>(choices[i].label, choices[i].options,
									choices[i].getSelected, choices[i].onSelect,
									dropdownSize);
			buttons.add<Button>("Regenerate", choices[i].regenerate,
								buttonSize);
		}
	}
}

// Each ecosystem picks its own pattern, and each pair picks a link.
Interface &Interface::buildEcosystemChoices(FlexBox &page) {
	using Kind = AttractionPattern::Kind;
	std::vector<EcosystemChoice> ecosystems;
	for (std::size_t block = 0; block < AttractionPattern::_ecosystems; ++block)
		ecosystems.push_back(
			{"Ecosystem " + std::to_string(block + 1),
			 AttractionPattern::blockNames(),
			 [this, block] { return _settings.getEcosystemPattern(block); },
			 [this, block](std::size_t index) {
				 _settings.setEcosystemPattern(block, static_cast<Kind>(index));
			 },
			 [this, block] { _settings.regenerateEcosystem(block); }});
	std::vector<EcosystemChoice> links;
	for (std::size_t a = 0; a < AttractionPattern::_ecosystems; ++a)
		for (std::size_t b = a + 1; b < AttractionPattern::_ecosystems; ++b) {
			const std::size_t link = AttractionPattern::linkIndex(a, b);
			links.push_back(
				{"Link " + std::to_string(a + 1) + " - " +
					 std::to_string(b + 1),
				 AttractionPattern::linkNames(),
				 [this, link] { return _settings.getEcosystemLink(link); },
				 [this, link](std::size_t index) {
					 _settings.setEcosystemLink(link, static_cast<Kind>(index));
				 },
				 [this, link] { _settings.regenerateLink(link); }});
		}

	_ecosystemChoices = &page.add<FlexBox>("", raylib::Vector2::Zero(),
										   FlexBox::Direction::Column, 0.0f);
	addInRows(*_ecosystemChoices, ecosystems);
	addInRows(*_ecosystemChoices, links);
	return showEcosystemChoices();
}

// The per-ecosystem dropdowns only matter for the Ecosystems pattern.
Interface &Interface::showEcosystemChoices() {
	_ecosystemChoices->setVisible(_settings.getAttractionPattern() ==
								  AttractionPattern::Ecosystems);
	_panel.layout();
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
				if (!_world.hasGpu())
					return std::string("Compute: CPU (no GPU)");
				return std::string("Compute: ") +
					   (_display.isGpuCompute() ? "GPU" : "CPU");
			},
			[this] { _display.setGpuCompute(!_display.isGpuCompute()); })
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
			});
	return *this;
}

Interface &Interface::buildContextMenu() {
	_menu.addItem("Generate attraction",
				  [this] { _settings.generateAttraction(); });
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
	return _display.isDebugView();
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

static bool logFileResult(bool ok, const char *action, const char *path) {
	if (ok)
		TraceLog(LOG_INFO, "%s %s: ok", action, path);
	else
		TraceLog(LOG_WARNING, "%s %s: failed", action, path);
	return ok;
}

Interface &Interface::saveSettings() {
	_display.setUiScale(_panel.getScale());
	logFileResult(_settings.saveToFile(_settingsPath), "Save", _settingsPath);
	logFileResult(_display.saveToFile(_displayPath), "Save", _displayPath);
	return *this;
}

Interface &Interface::loadSettings() {
	if (logFileResult(_settings.loadFromFile(_settingsPath), "Load",
					  _settingsPath))
		applySettings();
	if (logFileResult(_display.loadFromFile(_displayPath), "Load",
					  _displayPath))
		applyDisplay();
	return *this;
}

Interface &Interface::applySettings() {
	_world.setSize(_settings.getWorldSize());
	if (_world.getParticleCount() != _settings.getParticleCount()) respawn();
	return showEcosystemChoices();
}

Interface &Interface::applyDisplay() {
	_focus.releaseAll();
	_display.apply();
	_panel.setScale(_display.getUiScale());
	return *this;
}

Interface &Interface::respawn() {
	_world.clear().spawn(_settings.getParticleCount());
	return *this;
}

Interface &Interface::toggleDebugView() noexcept {
	_display.setDebugView(!_display.isDebugView());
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
