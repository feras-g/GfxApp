#include "Win32Event.h"

#include <stdio.h>

#include <Engine/Window/Window.h>
#include <Engine/Window/Input.h>
#include <Engine/Core/App.h>
#include <ThirdParty/imgui/backends/imgui_impl_win32.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT CALLBACK Win32Event::handleEvents(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (ImGui_ImplWin32_WndProcHandler(hwnd, uMsg, wParam, lParam))
	{
		return true;
	}

	static bool s_InSizeMove = false;
	static bool s_InResize = false;
	static bool s_InSuspend = false;
	static bool s_IsMinimized = false;
	static bool s_IsMaximized = false;

	if (m_hwnd == nullptr)
	{
		m_hwnd = hwnd;
	}

	auto app = reinterpret_cast<App*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));

	switch (uMsg)
	{
		case WM_CREATE:
		if (lParam)
		{
			auto params = reinterpret_cast<LPCREATESTRUCTW>(lParam);
			SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(params->lpCreateParams));
		}
		break;
		case WM_PAINT:
		{
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hwnd, &ps);
			EndPaint(hwnd, &ps);
		}
		break;
		case WM_CLOSE:
		{
			onClose();
			return 0;
		}
		break;
		case WM_MOUSEMOVE:
		{
			onMouseMove(lParam);
		}
		break;
		case WM_ENTERSIZEMOVE:
		{
			s_InSizeMove = true;
		}
		break;
		case WM_EXITSIZEMOVE:
		{
			s_InSizeMove = false;

			if (s_InResize)
			{
				RECT rc;
				GetClientRect(hwnd, &rc);

				app->onWindowSizeChanged(rc.right - rc.left, rc.bottom - rc.top);
				s_InResize = false;
			}
		}
		break;
		case WM_SIZE:
		{
			s_InResize = true;
			if (wParam == SIZE_MINIMIZED)
			{
				if (!s_IsMinimized)
				{
					s_IsMinimized = true;
					app->onSuspend();
				}
			}
			else if (s_IsMinimized)
			{
				s_IsMinimized = false;
				app->onResume();
			}
			else if (wParam == SIZE_MAXIMIZED)
			{
				RECT rc;
				GetClientRect(hwnd, &rc);
				app->onWindowSizeChanged(rc.right - rc.left, rc.bottom - rc.top);
				s_IsMaximized = true;
			}
			else if (wParam == SIZE_RESTORED)
			{
				if (s_IsMaximized)
				{
					RECT rc;
					GetClientRect(hwnd, &rc);
					app->onWindowSizeChanged(rc.right - rc.left, rc.bottom - rc.top);
					s_IsMaximized = false;
				}
			}
		}
		break;
	}
	
	return DefWindowProcA(hwnd, uMsg, wParam, lParam);
}

void Win32Event::onClose()
{
	DestroyWindow(m_hwnd);
	PostQuitMessage(0);
}

void Win32Event::onMouseMove(LPARAM lParam)
{
	Input& input = Input::getInstance();
	input.mousePosClient.x = GET_X_LPARAM(lParam);
	input.mousePosClient.y = GET_Y_LPARAM(lParam);
}

void Win32Event::onWindowSizeChanged(LPARAM lParam)
{

}

void Event::getEvents(bool& quit)
{
	MSG msg = {};
	if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
	{
		if (msg.message == WM_QUIT) { quit = true; }
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
}

