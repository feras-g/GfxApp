#ifndef GFXAPP_CORE_INCLUDE_WINDOW_WINDOW_HPP
#define GFXAPP_CORE_INCLUDE_WINDOW_WINDOW_HPP

#include <Engine/PlatformDefinitions.hpp>
#include <Utils/Singleton.hpp>
#include <Window/WindowIncludes.hpp>

class App;

struct WindowInfo
{
	uint32_t width = 1280;
	uint32_t height = 720;
	float aspectRatio = 1.0f;
	const char* title = "Engine Window";
	App* user_data = nullptr;
};

class Window
{
public:
	Window() = default;
	virtual ~Window() = default;

	virtual bool init(const WindowInfo& info) = 0;
	virtual WindowHandle getHandle() const = 0;

	uint32_t getWidth() const
	{
		return info.width;
	}

	uint32_t getHeight() const
	{
		return info.height;
	}

	float getAspectRatio() const
	{
		return info.aspectRatio;
	}

	void SetAspectRatio(float aspectRatio)
	{
		info.aspectRatio = aspectRatio;
	}

	WindowInfo info;
};

#endif  // GFXAPP_CORE_INCLUDE_WINDOW_WINDOW_HPP
