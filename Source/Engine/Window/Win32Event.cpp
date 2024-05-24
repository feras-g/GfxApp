#include "Win32Event.h"

#include <stdio.h>

#include <Engine/Window/Window.h>
#include <Engine/Window/Input.h>
#include <Engine/Core/App.h>

LRESULT CALLBACK Win32Event::handleEvents(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	static bool s_InSizeMove = false;
	static bool s_InResize = false;
	static bool s_InSuspend = false;
	static bool s_IsMinimized = false;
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
				printf("Resized : width = %d, height = %d\n", rc.right - rc.left, rc.bottom - rc.top);
				s_InResize = false;
			}
		}
		break;
		case WM_SIZE:
		{
			
			if (wParam == SIZE_MINIMIZED)
			{
				if (not s_IsMinimized)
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

