#include "Window.h"
#include <Engine/Window/Window.h>
#include <Engine/Window/Win32Event.h>

#include <Windowsx.h>
#include <ShellScalingApi.h>

class Win32Window : public Window
{
public:
	int initWin32(const WindowInfo& info);
	void create(const WindowInfo& info);
	
private:
	static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
	{
		return static_cast<Win32Event*>(&Event::getInstance())->handleEvents(hwnd, uMsg, wParam, lParam);
	}
	HINSTANCE m_hinstance = nullptr;
	HWND m_hwnd = nullptr;
};

void Window::init(const WindowInfo& info)
{
	if (static_cast<Win32Window*>(this)->initWin32(info) != 0)
	{
		printf("Failed to initialize window\n");
	}
}

int Win32Window::initWin32(const WindowInfo& info)
{
	// Register class
	WNDCLASSEXA wcex = {};
	wcex.cbSize = sizeof(WNDCLASSEXW);
	wcex.style = CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc = StaticWndProc;
	wcex.hInstance = m_hinstance;
	wcex.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	wcex.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
	wcex.lpszClassName = "$safeprojectname$WindowClass";

	if (!RegisterClassExA(&wcex))
	{
		return 1;
	}

	// Create window
	RECT rc = { 0, 0, static_cast<LONG>(info.width), static_cast<LONG>(info.height) };

	AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

	m_hwnd = CreateWindowExA(0, wcex.lpszClassName, info.title, WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
		nullptr, nullptr, m_hinstance,
		info.user_data);

	if (!m_hwnd)
	{
		return 1;
	}

	ShowWindow(m_hwnd, SW_SHOW);
	GetClientRect(m_hwnd, &rc);

	return 0;
}
