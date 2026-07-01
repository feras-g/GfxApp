#ifndef GFXAPP_CORE_INCLUDE_WINDOW_WIN32EVENT_HPP
#define GFXAPP_CORE_INCLUDE_WINDOW_WIN32EVENT_HPP

#include <Window/Event.hpp>
#include <Windowsx.h>
#include <ShellScalingApi.h>

class Win32Event : public Event
{
public:
	LRESULT CALLBACK HandleEvents(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
	
	void OnClose();
	void OnMouseMove(LPARAM lParam);
	void OnWindowSizeChanged(LPARAM lParam);
	void OnKeyDown(WPARAM wParam);
	void OnKeyUp(WPARAM wParam);
	void OnMouseWheel(WPARAM wParam);
	void OnLeftMouseButtonDown(LPARAM lParam);
	void OnMiddleMouseButtonDown(LPARAM lParam);

private:
	HWND m_hwnd = nullptr;

	void SetKeyState(WPARAM wParam, bool isKeyDown);
};

#endif  // GFXAPP_CORE_INCLUDE_WINDOW_WIN32EVENT_HPP
