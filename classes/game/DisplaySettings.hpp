#ifndef DISPLAYSETTINGS_HPP
#define DISPLAYSETTINGS_HPP

#include "Object.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

class DisplaySettings : public Object {
  public:
	struct Resolution {
		int width;
		int height;
	};

	static constexpr std::array<Resolution, 6> _resolutions = {{
		{1280, 720},
		{1366, 768},
		{1600, 900},
		{1920, 1080},
		{2560, 1440},
		{3840, 2160},
	}};

  private:
	std::size_t _resolutionIndex;
	bool		_fullscreen;
	bool		_debugView;
	bool		_gpuCompute;
	int			_fpsLimit;
	float		_uiScale;

	static constexpr int _defaultFpsLimit = 60;
	static constexpr int _maxFpsLimit = 1000;

	static bool fitsMonitor(Resolution resolution) noexcept;

	const DisplaySettings &applyFullscreen() const;
	const DisplaySettings &applyWindowSize() const;

  public:
	DisplaySettings();
	DisplaySettings(DisplaySettings &&other) noexcept = default;
	DisplaySettings(const DisplaySettings &other) = default;
	DisplaySettings &operator=(DisplaySettings &&other) noexcept = default;
	DisplaySettings &operator=(const DisplaySettings &other) = default;
	~DisplaySettings() noexcept override = default;

	static std::vector<std::string> availableResolutionNames();

	Resolution	getResolution() const noexcept;
	std::size_t getResolutionIndex() const noexcept;
	void		setResolution(std::size_t index) noexcept;
	bool		isFullscreen() const noexcept;
	void		setFullscreen(bool fullscreen) noexcept;
	bool		isDebugView() const noexcept;
	void		setDebugView(bool debugView) noexcept;
	bool		isGpuCompute() const noexcept;
	void		setGpuCompute(bool gpuCompute) noexcept;
	float		getFpsLimit() const noexcept;
	void		setFpsLimit(float limit) noexcept;
	float		getUiScale() const noexcept;
	void		setUiScale(float scale) noexcept;

	const DisplaySettings &apply() const;

	bool saveToFile(const std::string &path) const;
	bool loadFromFile(const std::string &path);

	std::string_view className() const noexcept override;
};

#endif // DISPLAYSETTINGS_HPP
