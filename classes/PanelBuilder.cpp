#include "PanelBuilder.hpp"

#include "AttractionMatrix.hpp"
#include "Button.hpp"
#include "Dropdown.hpp"

PanelBuilder::PanelBuilder(FlexBox &page, SimulationSettings &settings) noexcept
	: _page(page), _settings(settings), _lastSlider(nullptr) {
}

PanelBuilder &PanelBuilder::setting(const std::string &label, float min,
									float max, float step, Getter getter,
									Setter setter) {
	SimulationSettings &settings = _settings;
	return slider(
		label, min, max, step,
		[&settings, getter] { return (settings.*getter)(); },
		[&settings, setter](float value) { (settings.*setter)(value); });
}

PanelBuilder &PanelBuilder::slider(const std::string &label, float min,
								   float max, float step,
								   const std::function<float()>		&getValue,
								   const std::function<void(float)> &setValue) {
	_lastSlider = &_page.add<Slider>(label, min, max, step, getValue, setValue);
	return *this;
}

PanelBuilder &PanelBuilder::button(const std::string		   &label,
								   const std::function<void()> &onClick) {
	_page.add<Button>(label, onClick);
	return *this;
}

PanelBuilder &
PanelBuilder::labelButton(const std::function<std::string()> &getLabel,
						  const std::function<void()>		 &onClick) {
	Button &button = _page.add<Button>(getLabel(), nullptr);
	button.setOnClick([&button, getLabel, onClick] {
		onClick();
		button.setLabel(getLabel());
	});
	return *this;
}

PanelBuilder &
PanelBuilder::dropdown(const std::string					  &label,
					   const std::vector<std::string>		  &options,
					   const std::function<std::size_t()>	  &getSelected,
					   const std::function<void(std::size_t)> &onSelect) {
	_page.add<Dropdown>(label, options, getSelected, onSelect);
	return *this;
}

PanelBuilder &PanelBuilder::attractionMatrix() {
	_page.add<AttractionMatrix>(_settings);
	return *this;
}

PanelBuilder &PanelBuilder::minimumFollowsRadius() {
	if (_lastSlider == nullptr) return *this;
	Slider &slider = *_lastSlider;
	slider.setMin(_settings.getRadius());
	_settings.addRadiusListener(
		[&slider](float radius) { slider.setMin(radius); });
	return *this;
}
