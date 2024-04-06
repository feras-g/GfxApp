#include "Window.h"
#include <Engine/Window/Window.h>
#include <Engine/Window/Win32Input.h>

#include <Windowsx.h>
#include <ShellScalingApi.h>

// https://learn.microsoft.com/en-us/windows/win32/learnwin32/what-is-a-window-

class Win32Window : public Window
{
public:
	void initWin32(const WindowInfo& info);
	Win32Input input_handler;
private:
	HINSTANCE m_hinstance;
	HWND m_hwnd;
};

void Window::init(const WindowInfo& info)
{
	static_cast<Win32Window*>(this)->initWin32(info);
}

static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	Win32Window* self;
	if (uMsg == WM_NCCREATE) 
	{
		LPCREATESTRUCT lpcs = reinterpret_cast<LPCREATESTRUCT>(lParam);
		self = static_cast<Win32Window*>(lpcs->lpCreateParams);
		SetWindowLongPtr(hwnd, GWLP_USERDATA,
			reinterpret_cast<LONG_PTR>(self));
	}
	else 
	{
		self = reinterpret_cast<Win32Window*>(
			GetWindowLongPtr(hwnd, GWLP_USERDATA));
	}
	if (self) 
	{
		return self->input_handler.WndProc(hwnd, uMsg, wParam, lParam);
	}
	return DefWindowProc(hwnd, uMsg, wParam, lParam);
}



void Win32Window::initWin32(const WindowInfo& info)
{
	printf("Initializing Win32 window\n");
	//SetProcessDpiAwareness(PROCESS_PER_MONITOR_DPI_AWARE);
	
	HDC hdc = GetDC(NULL);
	int dpiX = GetDeviceCaps(hdc, LOGPIXELSX);
	int dpiY = GetDeviceCaps(hdc, LOGPIXELSY);
	ReleaseDC(NULL, hdc);

	WNDCLASSA wca
	{
		.style = 0,
		.lpfnWndProc = StaticWndProc,
		.cbClsExtra = 0,
		.cbWndExtra = 0,
		.hInstance = nullptr,
		.hIcon = LoadIcon(NULL, IDI_APPLICATION),
		.hCursor = LoadCursor(NULL, IDC_ARROW),
		.hbrBackground = NULL,
		.lpszMenuName = NULL,
		.lpszClassName = info.title
	};

	RegisterClassA(&wca);

	m_hinstance = GetModuleHandle(nullptr);

	// Creation
	DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MAXIMIZEBOX | WS_SIZEBOX;

	// Coordinates of the top-left corner in a centered window
	int top = (GetSystemMetrics(SM_CYSCREEN) - info.height) / 2;
	int left = (GetSystemMetrics(SM_CXSCREEN) - info.width) / 2;

	CreateWindowA(info.title, info.title, style, left, top, info.width, info.height, nullptr, nullptr, m_hinstance, this);

	SetWindowLongA(m_hwnd, GWL_STYLE, style);
	SetWindowPos(m_hwnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
	ShowWindow(m_hwnd, SW_SHOW);
}
