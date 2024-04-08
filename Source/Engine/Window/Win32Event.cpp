#include "Win32Event.h"

#include <stdio.h>

#include <Engine/Window/Window.h>

LRESULT CALLBACK Win32Event::handleEvents(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (m_hwnd == nullptr)
	{
		m_hwnd = hwnd;
	}

	switch (uMsg)
	{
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
	mousePosClient.x = GET_X_LPARAM(lParam);
	mousePosClient.y = GET_Y_LPARAM(lParam);
}

bool Event::hasEvents(bool& quit)
{
	printf("Poll Events\n");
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

