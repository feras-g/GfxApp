#pragma once

#include <Engine/Window/Event.h>
#include <Windowsx.h>
#include <ShellScalingApi.h>

class Win32Event : public Event
{
public:
	void pollEvents();
	LRESULT CALLBACK handleEvents(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
	HWND hwnd;
};