#pragma once

#include <Engine/Window/Event.h>
#include <Windowsx.h>
#include <ShellScalingApi.h>

class Win32Event : public Event
{
public:
	void pollEvents();
	LRESULT CALLBACK handleEvents(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
	
	void onClose();
	void onMouseMove(LPARAM lParam);
	void onWindowSizeChanged(LPARAM lParam);
private:
	HWND m_hwnd = nullptr;
};