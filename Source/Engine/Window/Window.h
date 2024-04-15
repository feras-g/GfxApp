#pragma once

#include <Engine/Util/Singleton.hpp>
#include <Engine/Window/WindowIncludes.h>


#include <windows.h>

class App;

struct WindowInfo
{
	uint32_t width = 1280;
	uint32_t height = 720;
	const char* title = "Engine Window";
	App* user_data;
};

class Window : public Singleton<Window>
{
public:
	Window() = default;

	bool init(const WindowInfo& info);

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
protected:
	~Window() = default;
};