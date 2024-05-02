#pragma once

#include <Engine/Core/PlatformDefinitions.h>
#include <Engine/Util/Singleton.hpp>
#include <Engine/Window/WindowIncludes.h>

class App;

struct WindowInfo
{
	uint32_t width = 1280;
	uint32_t height = 720;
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
		return (float)info.width / info.height;
	}

	WindowInfo info;
};