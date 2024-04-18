#include "Window.h"
#include <Engine/Window/Window.h>
#include <Engine/Window/Win32Event.h>

#include <Windowsx.h>
#include <ShellScalingApi.h>

#include <string>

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

bool Window::init(const WindowInfo& info)
{
	if (static_cast<Win32Window*>(this)->initWin32(info) == -1)
	{
		return false;
	}

	return true;
}

std::string GetLastErrorAsString()
{
	//Get the error message ID, if any.
	DWORD errorMessageID = ::GetLastError();
	if (errorMessageID == 0) {
		return std::string(); //No error message has been recorded
	}

	LPSTR messageBuffer = nullptr;

	//Ask Win32 to give us the string version of that message ID.
	//The parameters we pass in, tell Win32 to create the buffer that holds the message for us (because we don't yet know how long the message string will be).
	size_t size = FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
		NULL, errorMessageID, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPSTR)&messageBuffer, 0, NULL);

	//Copy the error message into a std::string.
	std::string message(messageBuffer, size);

	//Free the Win32's string's buffer.
	LocalFree(messageBuffer);

	return message;
}

int Win32Window::initWin32(const WindowInfo& info)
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
		printf("Failed to initialize Win32 Window. Error = %s\n", GetLastErrorAsString().c_str());
		return -1;
	}

	/* 
	 * Create Window
	*/
	RECT rc = { 0, 0, static_cast<LONG>(info.width), static_cast<LONG>(info.height) };
	AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

	m_hwnd = CreateWindowA(wc.lpszClassName, info.title, WS_OVERLAPPEDWINDOW, 0, 0, rc.right - rc.left, rc.bottom - rc.top, nullptr, nullptr, m_hinstance, info.user_data);

	if (!m_hwnd)
	{
		return -1;
	}

	ShowWindow(m_hwnd, SW_SHOW);
	GetClientRect(m_hwnd, &rc);

	return 0;
}
