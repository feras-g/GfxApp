#pragma once

#include <Core/Window/Event.h>
#include <Windowsx.h>
#include <ShellScalingApi.h>

class Win32Event : public Event
{
public:
	LRESULT CALLBACK handleEvents(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
	
	void onClose();
	void onMouseMove(LPARAM lParam);
	void onWindowSizeChanged(LPARAM lParam);
	void onKeyDown(WPARAM wParam);
	void onKeyUp(WPARAM wParam);
	void onMouseWheel(WPARAM wParam);
	void onLeftMouseButtonDown(LPARAM lParam);
	void onMiddleMouseButtonDown(LPARAM lParam);

private:
	HWND m_hwnd = nullptr;
};