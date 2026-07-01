#ifndef GFXAPP_CORE_INCLUDE_WINDOW_WIN32WINDOW_HPP
#define GFXAPP_CORE_INCLUDE_WINDOW_WIN32WINDOW_HPP

#include <Window/Window.hpp>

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

#endif  // GFXAPP_CORE_INCLUDE_WINDOW_WIN32WINDOW_HPP
