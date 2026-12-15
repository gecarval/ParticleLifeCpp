#ifndef INTERFACE_HPP
#define INTERFACE_HPP

#include "CameraController.hpp"
#include "ContextMenu.hpp"
#include "DisplaySettings.hpp"
#include "FlexBox.hpp"
#include "Focus.hpp"
#include "Object.hpp"
#include "SimulationSettings.hpp"
#include "Vector2.hpp"
#include "World.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

class Interface : public Object {
  private:
	World				  &_world;
	CameraController	  &_camera;
	SimulationSettings	  &_settings;
	DisplaySettings		  &_display;
	Focus				   _focus;
	FlexBox				   _panel;
	ContextMenu			   _menu;
	raylib::Vector2		   _rightPressPosition;
	std::vector<FlexBox *> _pages;
	FlexBox				  *_ecosystemChoices;

	static constexpr float _rightClickMaxDrag = 5.0f;

	Interface &buildSettingsPanel();
	FlexBox	  &addPage();
	Interface &buildParticlesPage(FlexBox &page);
	Interface &buildForcesPage(FlexBox &page);
	Interface &buildWorldPage(FlexBox &page);
	Interface &buildTablePage(FlexBox &page);
	Interface &buildEcosystemChoices(FlexBox &page);
	Interface &showEcosystemChoices();
	Interface &buildDisplayPage(FlexBox &page);
	Interface &showPage(std::size_t index);
	Interface &buildContextMenu();
	Interface &handleShortcuts();
	bool	   rightClicked(raylib::Vector2 mouse);

	Interface &respawn();
	Interface &saveSettings();
	Interface &loadSettings();
	Interface &applyDisplay();
	Interface &applySettings();
	Interface &toggleDebugView() noexcept;
	Interface &toggleSettings() noexcept;

  public:
	Interface(World &world, CameraController &camera,
			  SimulationSettings &settings, DisplaySettings &display);
	Interface(Interface &&other) = delete;
	Interface(const Interface &other) = delete;
	Interface &operator=(Interface &&other) = delete;
	Interface &operator=(const Interface &other) = delete;
	~Interface() noexcept override = default;

	bool			 update();
	const Interface &draw() const;
	bool			 isDebugView() const noexcept;
	bool			 isTyping() const noexcept;

	static constexpr const char *_settingsPath = "settings.json";
	static constexpr const char *_displayPath = "display.json";

	std::string_view className() const noexcept override;
};

#endif // INTERFACE_HPP
