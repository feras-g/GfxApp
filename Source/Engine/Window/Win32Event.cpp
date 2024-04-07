#include "Win32Event.h"

#include <stdio.h>

LRESULT CALLBACK Win32Event::handleEvents(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch (uMsg)
	{
		case WM_DESTROY:
			PostQuitMessage(0);
			return 0;
		case WM_PAINT:
		{
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hwnd, &ps);
			// All painting occurs here, between BeginPaint and EndPaint.
			FillRect(hdc, &ps.rcPaint, (HBRUSH)(COLOR_WINDOW + 1));
			EndPaint(hwnd, &ps);
		}
		return 0;
		case WM_KEYDOWN:
			printf("Key down\n");
			return 0;
		case WM_MOUSEMOVE: // https://learn.microsoft.com/en-us/windows/win32/learnwin32/mouse-movement
			mousePosClient.x = GET_X_LPARAM(lParam);
			mousePosClient.y = GET_Y_LPARAM(lParam);
			return 0;
	}

	return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

void Win32Event::pollEvents()
{
	MSG msg = {};
	if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
}

void Event::poll()
{
	printf("Poll Events\n");
	static_cast<Win32Event*>(this)->pollEvents();
}

