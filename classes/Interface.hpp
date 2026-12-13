#ifndef INTERFACE_HPP
#define INTERFACE_HPP

#include "CameraController.hpp"
#include "ContextMenu.hpp"
#include "FlexBox.hpp"
#include "Object.hpp"
#include "Slider.hpp"
#include "Vector2.hpp"
#include "World.hpp"

#include <cstddef>
#include <string_view>

class Interface : public Object {
  private:
	World			 &_world;
	CameraController &_camera;
	FlexBox			  _settings;
	ContextMenu		  _menu;
	bool			  _debugView;
	std::size_t		  _spawnCount;
	raylib::Vector2	  _rightPressPosition;
	Slider			 *_attractionSlider;
	Slider			 *_repulsionSlider;

	static constexpr float _rightClickMaxDrag = 5.0f;

	Interface &buildSettingsPanel();
	Interface &buildContextMenu();
	Interface &handleShortcuts();
	bool	   rightClicked(raylib::Vector2 mouse);

	Interface &respawn();
	Interface &toggleDebugView() noexcept;
	Interface &toggleSettings() noexcept;

  public:
	Interface(World &world, CameraController &camera,
			  std::size_t spawnCount = 2000);
	Interface(Interface &&other) = delete;
	Interface(const Interface &other) = delete;
	Interface &operator=(Interface &&other) = delete;
	Interface &operator=(const Interface &other) = delete;
	~Interface() noexcept override = default;

	bool			 update();
	const Interface &draw() const;
	bool			 isDebugView() const noexcept;
	bool			 isTyping() const noexcept;

	std::string_view className() const noexcept override;
};

#endif // INTERFACE_HPP
