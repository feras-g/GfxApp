#include "Win32Event.h"

#include <stdio.h>

#include <Engine/Window/Window.h>
#include <Engine/Window/Input.h>
#include <Engine/Core/App.h>

LRESULT CALLBACK Win32Event::handleEvents(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	static bool s_in_sizemove = false;
	static bool s_in_resize = false;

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
		case WM_MOUSEMOVE:
		{
			onMouseMove(lParam);
		}
		break;
		case WM_ENTERSIZEMOVE:
		{
			s_in_sizemove = true;
		}
		break;
		case WM_EXITSIZEMOVE:
		{
			s_in_sizemove = false;

			if (s_in_resize)
			{
				RECT rc;
				GetClientRect(hwnd, &rc);
				printf("Resized : width = %d, height = %d\n", rc.right - rc.left, rc.bottom - rc.top);
				s_in_resize = false;
			}
		}
		break;
		case WM_SIZE:
		{
			if (!s_in_sizemove)
			{
				// Handle maximize/minimize window
				RECT rc;
				GetClientRect(hwnd, &rc);
				// rc.right - rc.left, rc.bottom - rc.top
			}
			else
			{
				s_in_resize = true;
			}

		}
		break;
	}
	
	return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

void Win32Event::pollEvents()
{
	MSG msg = {};
	while (WM_QUIT != msg.message)
	{
		if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}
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

bool Event::hasEvents(bool& quit)
{
	//printf("Poll Events\n");
	MSG msg = {};
	if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
	{
		if (msg.message == WM_QUIT)
		{
			quit = true;
		}
		TranslateMessage(&msg);
		DispatchMessage(&msg);
		return true;
	}

	return false;
}

