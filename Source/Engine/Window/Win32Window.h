#pragma once

#include <Engine/Window/Window.h>

class Win32Window : public Window
{
public:
	bool init(const WindowInfo& info) override;
	WindowHandle getHandle() const override;

	bool initWin32(const WindowInfo& info);
private:

	HINSTANCE m_hinstance = nullptr;
	HWND m_hwnd = nullptr;
};