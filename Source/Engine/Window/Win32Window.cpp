#include "Window.h"
#include <Engine/Window/Window.h>
#include <Engine/Window/Win32Event.h>

#include <Windowsx.h>
#include <ShellScalingApi.h>

#include <thread>

class Win32Window : public Window
{
public:
	void initWin32(const WindowInfo& info);
	void create(const WindowInfo& info);
	
private:
	HINSTANCE m_hinstance = nullptr;
	HWND m_hwnd = nullptr;
	static LRESULT CALLBACK StaticWndProc(
		HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
	{
		// https://devblogs.microsoft.com/oldnewthing/20191014-00/?p=102992
		Win32Window* self;
		if (uMsg == WM_NCCREATE) {
			LPCREATESTRUCT lpcs = reinterpret_cast<LPCREATESTRUCT>(lParam);
			self = static_cast<Win32Window*>(lpcs->lpCreateParams);
			self->m_hwnd = hwnd; // save the window handle too!
			SetWindowLongPtr(hwnd, GWLP_USERDATA,
				reinterpret_cast<LONG_PTR>(self));
		}
		else {
			self = reinterpret_cast<Win32Window*>(
				GetWindowLongPtr(hwnd, GWLP_USERDATA));
		}
		if (self) {
			static_cast<Win32Event*>(&Event::getInstance())->handleEvents(hwnd, uMsg, wParam, lParam);
		}
		return DefWindowProc(hwnd, uMsg, wParam, lParam);
	}
};

void Window::init(const WindowInfo& info)
{
	static_cast<Win32Window*>(this)->initWin32(info);
}

void Win32Window::initWin32(const WindowInfo& info)
{
	// https://github.com/microsoft/Windows-classic-samples/tree/main/Samples/Win7Samples/begin/LearnWin32/HelloWorld
 
	// Register the window class.
	const wchar_t CLASS_NAME[] = L"Sample Window Class";

	WNDCLASS wc = { };

	wc.lpfnWndProc = StaticWndProc;
	wc.hInstance = m_hinstance;
	wc.lpszClassName = CLASS_NAME;

	RegisterClass(&wc);

	// Create the window.
	m_hwnd = CreateWindowEx(
		0,                              // Optional window styles.
		CLASS_NAME,                     // Window class
		L"Learn to Program Windows",    // Window text
		WS_OVERLAPPEDWINDOW,            // Window style

		// Size and position
		CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,

		NULL,       // Parent window    
		NULL,       // Menu
		m_hinstance,  // Instance handle
		(LPVOID)this        // Additional application data
	);
	
	static_cast<Win32Event*>(&Event::getInstance())->hwnd = m_hwnd;
	
	ShowWindow(m_hwnd, SW_SHOW);
}
