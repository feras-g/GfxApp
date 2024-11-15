
#include <Core/Window/Win32Window.h>
#include <Core/Window/Win32Event.h>
#include <Core/Window/Win32Window.h>

#include <Windowsx.h>
#include <ShellScalingApi.h>

#include <string>

static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	return static_cast<Win32Event*>(&Event::getInstance())->handleEvents(hwnd, uMsg, wParam, lParam);
}

bool Win32Window::init(const WindowInfo& info)
{
	return initWin32(info);
}

WindowHandle Win32Window::getHandle() const
{
	return m_hwnd;
}

bool Win32Window::initWin32(const WindowInfo& info)
{
	/* Register Window class
	 * Uses ANSI encoding for characters
	 * Function calls must use ANSI variant : RegisterClassA, CreateWindowA, DefWindowProcA
	*/
	WNDCLASSA wc =
	{
		// Mandatory fields
		.lpfnWndProc = StaticWndProc,
		.hInstance = m_hinstance = GetModuleHandle(NULL),
		.lpszClassName = "CLASS_NAME",
	};
	
	// Optional fields
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_GRAYTEXT);

	if (!RegisterClassA(&wc))
	{
		printf("Failed to initialize Win32 Window. Error = %lu\n", GetLastError());
		return false;
	}

	/* 
	 * Create Window
	*/
	RECT rc = { 0, 0, static_cast<LONG>(info.width), static_cast<LONG>(info.height) };
	AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
	this->info = info;
	this->info.aspectRatio = this->info.width / (float)this->info.height;
	m_hwnd = CreateWindowA(wc.lpszClassName, info.title, WS_OVERLAPPEDWINDOW, 0, 0, rc.right - rc.left, rc.bottom - rc.top, nullptr, nullptr, m_hinstance, info.user_data);

	if (!m_hwnd)
	{
		return false;
	}

	ShowWindow(m_hwnd, SW_SHOW);
	GetClientRect(m_hwnd, &rc);

	return true;
}
