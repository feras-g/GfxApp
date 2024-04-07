#pragma once

#include <Engine/Window/WindowIncludes.h>

#include <windows.h>

struct WindowInfo
{
	uint32_t width = 1280;
	uint32_t height = 720;
	const char* title = "Engine Window";
};

class Window
{
public:
	
	static Window& getInstance()
	{
		if (p_window == nullptr)
		{
			p_window = new Window;
			return *p_window;
		}

		return *p_window;
	}
	
	void init(const WindowInfo& info);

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

protected:
	WindowInfo info;
	static inline Window* p_window;
	Window() = default;
	~Window() = default;
};