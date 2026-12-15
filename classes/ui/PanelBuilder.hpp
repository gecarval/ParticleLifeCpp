#ifndef PANELBUILDER_HPP
#define PANELBUILDER_HPP

#include "FlexBox.hpp"
#include "SimulationSettings.hpp"
#include "Slider.hpp"

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

class PanelBuilder {
  public:
	using Getter = float (SimulationSettings::*)() const;
	using Setter = void (SimulationSettings::*)(float);

  private:
	FlexBox			   &_page;
	SimulationSettings &_settings;
	Slider			   *_lastSlider;

  public:
	PanelBuilder(FlexBox &page, SimulationSettings &settings) noexcept;
	PanelBuilder(PanelBuilder &&other) noexcept = default;
	PanelBuilder(const PanelBuilder &other) = delete;
	PanelBuilder &operator=(PanelBuilder &&other) = delete;
	PanelBuilder &operator=(const PanelBuilder &other) = delete;
	~PanelBuilder() noexcept = default;

	PanelBuilder &setting(const std::string &label, float min, float max,
						  float step, Getter getter, Setter setter);
	PanelBuilder &slider(const std::string &label, float min, float max,
						 float step, const std::function<float()> &getValue,
						 const std::function<void(float)> &setValue);
	PanelBuilder &button(const std::string			 &label,
						 const std::function<void()> &onClick);
	PanelBuilder &labelButton(const std::function<std::string()> &getLabel,
							  const std::function<void()>		 &onClick);
	PanelBuilder &dropdown(const std::string					  &label,
						   const std::vector<std::string>		  &options,
						   const std::function<std::size_t()>	  &getSelected,
						   const std::function<void(std::size_t)> &onSelect);
	PanelBuilder &attractionMatrix();
	PanelBuilder &minimumFollowsRadius();
};

#endif // PANELBUILDER_HPP
