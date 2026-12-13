#ifndef SLIDER_HPP
#define SLIDER_HPP

#include "UI.hpp"

#include <functional>
#include <string>
#include <string_view>

class Slider : public UI {
  private:
	std::string				   _label;
	float					   _min;
	float					   _max;
	float					   _step;
	std::function<float()>	   _getValue;
	std::function<void(float)> _setValue;
	bool					   _hovered;
	bool					   _dragging;

	static constexpr float _trackOffset = 22.0f;
	static constexpr float _trackHeight = 6.0f;
	static constexpr float _knobRadius = 7.0f;

	float valueAt(float mouseX) const noexcept;
	int	  decimals() const noexcept;

  public:
	Slider(const std::string &label, float min, float max, float step,
		   const std::function<float()>		&getValue,
		   const std::function<void(float)> &setValue,
		   raylib::Vector2					 size = raylib::Vector2(200, 36));
	Slider(Slider &&other) noexcept = default;
	Slider(const Slider &other) = default;
	Slider &operator=(Slider &&other) noexcept = default;
	Slider &operator=(const Slider &other) = default;
	~Slider() noexcept override = default;

	bool update(raylib::Vector2 mouse) override;
	void draw() const override;

	float	getValue() const;
	Slider &setMin(float min) noexcept;

	std::string_view className() const noexcept override;
};

#endif // SLIDER_HPP
