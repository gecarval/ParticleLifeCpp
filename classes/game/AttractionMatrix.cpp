#include "AttractionMatrix.hpp"

#include "rlgl.h"

#include <algorithm>
#include <cmath>

static constexpr raylib::Color attractColor = raylib::Color(40, 200, 80, 255);
static constexpr raylib::Color repelColor = raylib::Color(220, 50, 60, 255);
static constexpr float		   minCellSizeForText = 34.0f;

AttractionMatrix::AttractionMatrix(SimulationSettings &settings, float width)
	: UI(raylib::Rectangle(0, 0, width, width + _infoHeight)),
	  _settings(settings), _hasHover(false), _hoveredRow(0), _hoveredColumn(0) {
}

float AttractionMatrix::gridSize() const noexcept {
	return _bounds.width - _headerSize;
}

float AttractionMatrix::cellSize() const noexcept {
	return gridSize() / static_cast<float>(_settings.getTypeCount());
}

raylib::Rectangle AttractionMatrix::gridBounds() const noexcept {
	return raylib::Rectangle(_bounds.x + _headerSize, _bounds.y + _headerSize,
							 gridSize(), gridSize());
}

raylib::Rectangle
AttractionMatrix::cellBounds(std::size_t row,
							 std::size_t column) const noexcept {
	const raylib::Rectangle grid = gridBounds();
	const float				size = cellSize();
	return raylib::Rectangle(grid.x + size * static_cast<float>(column),
							 grid.y + size * static_cast<float>(row), size,
							 size);
}

bool AttractionMatrix::findCell(raylib::Vector2 point, std::size_t &row,
								std::size_t &column) const noexcept {
	const raylib::Rectangle grid = gridBounds();
	if (!CheckCollisionPointRec(point, grid)) return false;
	const std::size_t last = _settings.getTypeCount() - 1;
	const float		  size = cellSize();
	row = std::min(static_cast<std::size_t>((point.y - grid.y) / size), last);
	column =
		std::min(static_cast<std::size_t>((point.x - grid.x) / size), last);
	return true;
}

raylib::Color AttractionMatrix::colorFor(float value) noexcept {
	raylib::Color color = value >= 0.0f ? attractColor : repelColor;
	const float	  strength = std::min(std::fabs(value), 1.0f);
	color.a = static_cast<unsigned char>(30 + 225 * strength);
	return color;
}

AttractionMatrix &AttractionMatrix::editHoveredCell() {
	const float wheel = GetMouseWheelMove();
	if (wheel != 0.0f) {
		const float value =
			_settings.getAttraction(_hoveredRow, _hoveredColumn) +
			wheel * _wheelStep;
		_settings.setAttraction(_hoveredRow, _hoveredColumn,
								std::clamp(value, _minValue, _maxValue));
	}
	if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
		_settings.setAttraction(_hoveredRow, _hoveredColumn, 0.0f);
	return *this;
}

bool AttractionMatrix::update(raylib::Vector2 mouse, Focus &focus) {
	if (!_visible) return false;
	_hasHover = focus.isMouseFreeFor(*this) &&
				findCell(mouse, _hoveredRow, _hoveredColumn);
	if (_hasHover) editHoveredCell();
	return contains(mouse);
}

const AttractionMatrix &AttractionMatrix::drawHeaders() const {
	const float		  size = cellSize();
	const std::size_t count = _settings.getTypeCount();
	for (std::size_t i = 0; i < count; ++i) {
		const raylib::Color color = _settings.getColor(i);
		const float			offset = _headerSize + size * static_cast<float>(i);
		DrawRectangleRec(raylib::Rectangle(_bounds.x + offset, _bounds.y, size,
										   _headerSize - 2),
						 color);
		DrawRectangleRec(raylib::Rectangle(_bounds.x, _bounds.y + offset,
										   _headerSize - 2, size),
						 color);
	}
	return *this;
}

// Up to 32 x 32 cells, so they go out as one quad batch. Each fill is
// inset by a pixel and the panel behind shows through as the grid lines.
const AttractionMatrix &AttractionMatrix::drawCellFills() const {
	const std::size_t		count = _settings.getTypeCount();
	const ::Texture2D		texture = GetShapesTexture();
	const ::Rectangle		source = GetShapesTextureRectangle();
	const float				u = (source.x + source.width / 2) / texture.width;
	const float				v = (source.y + source.height / 2) / texture.height;
	const float				size = cellSize() - 2.0f;
	const raylib::Rectangle grid = gridBounds();

	rlCheckRenderBatchLimit(static_cast<int>(4 * count * count));
	rlSetTexture(texture.id);
	rlBegin(RL_QUADS);
	rlTexCoord2f(u, v);
	for (std::size_t row = 0; row < count; ++row) {
		for (std::size_t column = 0; column < count; ++column) {
			const raylib::Color color =
				colorFor(_settings.getAttraction(row, column));
			const float x = grid.x + cellSize() * column + 1.0f;
			const float y = grid.y + cellSize() * row + 1.0f;
			rlColor4ub(color.r, color.g, color.b, color.a);
			rlVertex2f(x, y);
			rlVertex2f(x, y + size);
			rlVertex2f(x + size, y + size);
			rlVertex2f(x + size, y);
		}
	}
	rlEnd();
	rlSetTexture(0);
	return *this;
}

const AttractionMatrix &AttractionMatrix::drawCellValues() const {
	const std::size_t count = _settings.getTypeCount();
	for (std::size_t row = 0; row < count; ++row) {
		for (std::size_t column = 0; column < count; ++column) {
			const raylib::Rectangle cell = cellBounds(row, column);
			const char			   *text =
				TextFormat("%.2f", _settings.getAttraction(row, column));
			const int textWidth = MeasureText(text, _fontSize - 2);
			DrawText(text,
					 static_cast<int>(cell.x + (cell.width - textWidth) / 2),
					 static_cast<int>(cell.y + (cell.height - _fontSize) / 2),
					 _fontSize - 2, _textColor);
		}
	}
	return *this;
}

const AttractionMatrix &AttractionMatrix::drawCells() const {
	drawCellFills();
	if (cellSize() >= minCellSizeForText) drawCellValues();
	if (_hasHover)
		DrawRectangleLinesEx(cellBounds(_hoveredRow, _hoveredColumn), 2.0f,
							 _textColor);
	return *this;
}

const AttractionMatrix &AttractionMatrix::drawInfo() const {
	const int infoY =
		static_cast<int>(_bounds.y + _bounds.height - _infoHeight + 4);
	const char *text = "Scroll: adjust   Right-click: 0";
	if (_hasHover)
		text = TextFormat("Type %zu -> type %zu: %+.2f", _hoveredRow + 1,
						  _hoveredColumn + 1,
						  _settings.getAttraction(_hoveredRow, _hoveredColumn));
	DrawText(text, static_cast<int>(_bounds.x), infoY, _fontSize, _textColor);
	return *this;
}

void AttractionMatrix::draw() const {
	if (!_visible) return;
	drawHeaders();
	drawCells();
	drawInfo();
}

std::string_view AttractionMatrix::className() const noexcept {
	return "AttractionMatrix";
}
