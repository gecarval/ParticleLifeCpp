#include "DisplaySettings.hpp"

#include "json.hpp"
#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <fstream>

using Json = nlohmann::json;

DisplaySettings::DisplaySettings()
	: _resolutionIndex(0), _fullscreen(false), _debugView(false),
	  _gpuCompute(true), _fpsLimit(_defaultFpsLimit), _uiScale(1.0f) {
}

bool DisplaySettings::fitsMonitor(Resolution resolution) noexcept {
	if (!IsWindowReady()) return true;
	const int monitor = GetCurrentMonitor();
	return resolution.width <= GetMonitorWidth(monitor) &&
		   resolution.height <= GetMonitorHeight(monitor);
}

DisplaySettings::Resolution DisplaySettings::getResolution() const noexcept {
	return _resolutions[_resolutionIndex];
}

std::size_t DisplaySettings::getResolutionIndex() const noexcept {
	return _resolutionIndex;
}

// Presets are sorted by size, so the ones that fit the monitor are a prefix.
std::vector<std::string> DisplaySettings::availableResolutionNames() {
	std::vector<std::string> names;
	for (const Resolution &resolution : _resolutions) {
		if (!names.empty() && !fitsMonitor(resolution)) break;
		names.push_back(std::to_string(resolution.width) + "x" +
						std::to_string(resolution.height));
	}
	return names;
}

void DisplaySettings::setResolution(std::size_t index) noexcept {
	_resolutionIndex = std::min(index, _resolutions.size() - 1);
}

bool DisplaySettings::isFullscreen() const noexcept {
	return _fullscreen;
}

void DisplaySettings::setFullscreen(bool fullscreen) noexcept {
	_fullscreen = fullscreen;
}

bool DisplaySettings::isGpuCompute() const noexcept {
	return _gpuCompute;
}

void DisplaySettings::setGpuCompute(bool gpuCompute) noexcept {
	_gpuCompute = gpuCompute;
}

bool DisplaySettings::isDebugView() const noexcept {
	return _debugView;
}

void DisplaySettings::setDebugView(bool debugView) noexcept {
	_debugView = debugView;
}

float DisplaySettings::getFpsLimit() const noexcept {
	return static_cast<float>(_fpsLimit);
}

void DisplaySettings::setFpsLimit(float limit) noexcept {
	_fpsLimit =
		std::clamp(static_cast<int>(std::lround(limit)), 0, _maxFpsLimit);
}

const DisplaySettings &DisplaySettings::apply() const {
	applyFullscreen().applyWindowSize();
	SetTargetFPS(_fpsLimit);
	return *this;
}

const DisplaySettings &DisplaySettings::applyFullscreen() const {
	if (_fullscreen != IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE))
		ToggleBorderlessWindowed();
	return *this;
}

const DisplaySettings &DisplaySettings::applyWindowSize() const {
	if (_fullscreen) return *this;
	const Resolution resolution = getResolution();
	const int		 monitor = GetCurrentMonitor();
	const ::Vector2	 monitorOrigin = GetMonitorPosition(monitor);
	SetWindowSize(resolution.width, resolution.height);
	SetWindowPosition(
		static_cast<int>(monitorOrigin.x) +
			std::max(0, (GetMonitorWidth(monitor) - resolution.width) / 2),
		static_cast<int>(monitorOrigin.y) +
			std::max(0, (GetMonitorHeight(monitor) - resolution.height) / 2));
	return *this;
}

float DisplaySettings::getUiScale() const noexcept {
	return _uiScale;
}

void DisplaySettings::setUiScale(float scale) noexcept {
	_uiScale = scale;
}

bool DisplaySettings::saveToFile(const std::string &path) const {
	const Resolution resolution = getResolution();
	Json			 json;
	json["width"] = resolution.width;
	json["height"] = resolution.height;
	json["fullscreen"] = _fullscreen;
	json["debugView"] = _debugView;
	json["gpuCompute"] = _gpuCompute;
	json["fpsLimit"] = _fpsLimit;
	json["uiScale"] = _uiScale;

	std::ofstream file(path);
	if (!file) return false;
	file << json.dump(2) << '\n';
	return static_cast<bool>(file);
}

bool DisplaySettings::loadFromFile(const std::string &path) {
	std::ifstream file(path);
	if (!file) return false;
	try {
		const Json		 json = Json::parse(file);
		const Resolution current = getResolution();
		const int		 width = json.value("width", current.width);
		const int		 height = json.value("height", current.height);
		const auto		 match = std::find_if(
			_resolutions.begin(), _resolutions.end(),
			[width, height](Resolution resolution) {
				return resolution.width == width && resolution.height == height;
			});
		if (match != _resolutions.end())
			_resolutionIndex =
				static_cast<std::size_t>(match - _resolutions.begin());
		setFullscreen(json.value("fullscreen", _fullscreen));
		setDebugView(json.value("debugView", _debugView));
		setGpuCompute(json.value("gpuCompute", _gpuCompute));
		setUiScale(json.value("uiScale", _uiScale));
		setFpsLimit(static_cast<float>(json.value("fpsLimit", _fpsLimit)));
	} catch (const Json::exception &) {
		return false;
	}
	return true;
}

std::string_view DisplaySettings::className() const noexcept {
	return "DisplaySettings";
}
