#ifndef ATTRACTIONMATRIX_HPP
#define ATTRACTIONMATRIX_HPP

#include "SimulationSettings.hpp"
#include "UI.hpp"

#include <cstddef>
#include <string_view>

class AttractionMatrix : public UI {
  private:
	SimulationSettings &_settings;
	bool				_hasHover;
	std::size_t			_hoveredRow;
	std::size_t			_hoveredColumn;

	static constexpr float _headerSize = 14.0f;
	static constexpr float _infoHeight = 20.0f;
	static constexpr float _wheelStep = 0.05f;
	static constexpr float _minValue = -1.0f;
	static constexpr float _maxValue = 1.0f;

	float				 gridSize() const noexcept;
	float				 cellSize() const noexcept;
	raylib::Rectangle	 gridBounds() const noexcept;
	raylib::Rectangle	 cellBounds(std::size_t row,
									std::size_t column) const noexcept;
	bool				 findCell(raylib::Vector2 point, std::size_t &row,
								  std::size_t &column) const noexcept;
	static raylib::Color colorFor(float value) noexcept;

	AttractionMatrix	   &editHoveredCell();
	const AttractionMatrix &drawHeaders() const;
	const AttractionMatrix &drawCellFills() const;
	const AttractionMatrix &drawCellValues() const;
	const AttractionMatrix &drawCells() const;
	const AttractionMatrix &drawInfo() const;

  public:
	explicit AttractionMatrix(SimulationSettings &settings,
							  float				  width = 240.0f);
	AttractionMatrix(AttractionMatrix &&other) noexcept = default;
	AttractionMatrix(const AttractionMatrix &other) = default;
	AttractionMatrix &operator=(AttractionMatrix &&other) = delete;
	AttractionMatrix &operator=(const AttractionMatrix &other) = delete;
	~AttractionMatrix() noexcept override = default;

	bool update(raylib::Vector2 mouse, Focus &focus) override;
	void draw() const override;

	std::string_view className() const noexcept override;
};

#endif // ATTRACTIONMATRIX_HPP
