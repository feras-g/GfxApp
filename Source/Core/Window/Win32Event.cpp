#include "Win32Event.h"

#include <stdio.h>

#include <Core/App/App.h>
#include <Core/Window/Input.h>
#include <Core/Window/Window.h>
#include <ThirdParty/imgui/backends/imgui_impl_win32.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static float s_ClientWidth = 0.0f;
static float s_ClientHeight = 0.0f;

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

	InputManager& input = InputManager::getInstance();

	switch (uMsg)
	{
		case WM_CREATE:
		if (lParam)
		{
			auto params = reinterpret_cast<LPCREATESTRUCTW>(lParam);
			SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(params->lpCreateParams));

			RECT rc;
			GetClientRect(hwnd, &rc);
			s_ClientWidth = rc.right - rc.left;
			s_ClientHeight = rc.bottom - rc.top;
		}
		break;
		case WM_PAINT:
		{
			PAINTSTRUCT ps;
			BeginPaint(hwnd, &ps);
			EndPaint(hwnd, &ps);
		}
		break;
		case WM_CLOSE:
		{
			onClose();
			return 0;
		}
		break;
		case WM_LBUTTONDOWN:
		{
			input.mouse.isLeftMouseButtonDown = true;
			input.mouse.posLeftButtonClick.x = GET_X_LPARAM(lParam);
			input.mouse.posLeftButtonClick.y = GET_Y_LPARAM(lParam);

			app->onLeftMouseButtonDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
		}
		break;
		case WM_LBUTTONUP:
		{
			input.mouse.isLeftMouseButtonDown = false;
		}
		break;
		case WM_MBUTTONDOWN:
		{
			input.mouse.isMiddleMouseButtonDown = true;
			app->onMiddleMouseButtonDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
		}
		break;
		case WM_RBUTTONDOWN:
		{
			input.mouse.isRightMouseButtonDown = true;
			app->onRightMouseButtonDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
		};
		break;
		case WM_RBUTTONUP:
		{
			input.mouse.isRightMouseButtonDown = false;
		};
		break;
		case WM_MBUTTONUP:
		{
			input.mouse.isMiddleMouseButtonDown = false;
		}
		break;
		case WM_MOUSEMOVE:
		{
			input.mouse.posCursorClient.x = GET_X_LPARAM(lParam);
			input.mouse.posCursorClient.y = GET_Y_LPARAM(lParam);
			app->onMouseMove(input.mouse.posCursorClient.x, input.mouse.posCursorClient.y);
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
				s_ClientWidth = rc.right - rc.left;
				s_ClientHeight = rc.bottom - rc.top;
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
		case WM_KEYDOWN:
		{
            onKeyDown(wParam);
		}
		break;
		case WM_KEYUP:
		{
			onKeyUp(wParam);
		};
		break;
		case WM_MOUSEWHEEL:
		{
			onMouseWheel(wParam);
			app->onMouseWheel(GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA);
		};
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


	
}

void Win32Event::onWindowSizeChanged(LPARAM lParam)
{

}

static void setKeyState(WPARAM wParam, bool isKeyDown)
{
	InputManager& input = InputManager::getInstance();

	switch (wParam)
	{
	case VK_TAB: input.keyboard.keyState[EngineKey_Tab] = isKeyDown; break;
	case VK_LEFT: input.keyboard.keyState[EngineKey_LeftArrow] = isKeyDown; break;
	case VK_RIGHT: input.keyboard.keyState[EngineKey_RightArrow] = isKeyDown; break;
	case VK_UP: input.keyboard.keyState[EngineKey_UpArrow] = isKeyDown; break;
	case VK_DOWN: input.keyboard.keyState[EngineKey_DownArrow] = isKeyDown; break;
	case VK_PRIOR: input.keyboard.keyState[EngineKey_PageUp] = isKeyDown; break;
	case VK_NEXT: input.keyboard.keyState[EngineKey_PageDown] = isKeyDown; break;
	case VK_HOME: input.keyboard.keyState[EngineKey_Home] = isKeyDown; break;
	case VK_END: input.keyboard.keyState[EngineKey_End] = isKeyDown; break;
	case VK_INSERT: input.keyboard.keyState[EngineKey_Insert] = isKeyDown; break;
	case VK_DELETE: input.keyboard.keyState[EngineKey_Delete] = isKeyDown; break;
	case VK_BACK: input.keyboard.keyState[EngineKey_Backspace] = isKeyDown; break;
	case VK_SPACE: input.keyboard.keyState[EngineKey_Space] = isKeyDown; break;
	case VK_RETURN: input.keyboard.keyState[EngineKey_Enter] = isKeyDown; break;
	case VK_ESCAPE: input.keyboard.keyState[EngineKey_Escape] = isKeyDown; break;
	case VK_OEM_7: input.keyboard.keyState[EngineKey_Apostrophe] = isKeyDown; break;
	case VK_OEM_COMMA: input.keyboard.keyState[EngineKey_Comma] = isKeyDown; break;
	case VK_OEM_MINUS: input.keyboard.keyState[EngineKey_Minus] = isKeyDown; break;
	case VK_OEM_PERIOD: input.keyboard.keyState[EngineKey_Period] = isKeyDown; break;
	case VK_OEM_2: input.keyboard.keyState[EngineKey_Slash] = isKeyDown; break;
	case VK_OEM_1: input.keyboard.keyState[EngineKey_Semicolon] = isKeyDown; break;
	case VK_OEM_PLUS: input.keyboard.keyState[EngineKey_Equal] = isKeyDown; break;
	case VK_OEM_4: input.keyboard.keyState[EngineKey_LeftBracket] = isKeyDown; break;
	case VK_OEM_5: input.keyboard.keyState[EngineKey_Backslash] = isKeyDown; break;
	case VK_OEM_6: input.keyboard.keyState[EngineKey_RightBracket] = isKeyDown; break;
	case VK_OEM_3: input.keyboard.keyState[EngineKey_GraveAccent] = isKeyDown; break;
	case VK_CAPITAL: input.keyboard.keyState[EngineKey_CapsLock] = isKeyDown; break;
	case VK_SCROLL: input.keyboard.keyState[EngineKey_ScrollLock] = isKeyDown; break;
	case VK_NUMLOCK: input.keyboard.keyState[EngineKey_NumLock] = isKeyDown; break;
	case VK_SNAPSHOT: input.keyboard.keyState[EngineKey_PrintScreen] = isKeyDown; break;
	case VK_PAUSE: input.keyboard.keyState[EngineKey_Pause] = isKeyDown; break;
	case VK_NUMPAD0: input.keyboard.keyState[EngineKey_Keypad0] = isKeyDown; break;
	case VK_NUMPAD1: input.keyboard.keyState[EngineKey_Keypad1] = isKeyDown; break;
	case VK_NUMPAD2: input.keyboard.keyState[EngineKey_Keypad2] = isKeyDown; break;
	case VK_NUMPAD3: input.keyboard.keyState[EngineKey_Keypad3] = isKeyDown; break;
	case VK_NUMPAD4: input.keyboard.keyState[EngineKey_Keypad4] = isKeyDown; break;
	case VK_NUMPAD5: input.keyboard.keyState[EngineKey_Keypad5] = isKeyDown; break;
	case VK_NUMPAD6: input.keyboard.keyState[EngineKey_Keypad6] = isKeyDown; break;
	case VK_NUMPAD7: input.keyboard.keyState[EngineKey_Keypad7] = isKeyDown; break;
	case VK_NUMPAD8: input.keyboard.keyState[EngineKey_Keypad8] = isKeyDown; break;
	case VK_NUMPAD9: input.keyboard.keyState[EngineKey_Keypad9] = isKeyDown; break;
	case VK_DECIMAL: input.keyboard.keyState[EngineKey_KeypadDecimal] = isKeyDown; break;
	case VK_DIVIDE: input.keyboard.keyState[EngineKey_KeypadDivide] = isKeyDown; break;
	case VK_MULTIPLY: input.keyboard.keyState[EngineKey_KeypadMultiply] = isKeyDown; break;
	case VK_SUBTRACT: input.keyboard.keyState[EngineKey_KeypadSubtract] = isKeyDown; break;
	case VK_ADD: input.keyboard.keyState[EngineKey_KeypadAdd] = isKeyDown; break;
		//case IM_VK_KEYPAD_ENTER: input.keyboard.keyState[EngineKey_KeypadEnter] = isKeyDown; break;
	case VK_LSHIFT: input.keyboard.keyState[EngineKey_LeftShift] = isKeyDown; break;
	case VK_SHIFT: input.keyboard.keyState[EngineKey_ModShift] = isKeyDown; break;
	case VK_LCONTROL: input.keyboard.keyState[EngineKey_LeftCtrl] = isKeyDown; break;
	case VK_LMENU: input.keyboard.keyState[EngineKey_LeftAlt] = isKeyDown; break;
	case VK_LWIN: input.keyboard.keyState[EngineKey_LeftSuper] = isKeyDown; break;
	case VK_RSHIFT: input.keyboard.keyState[EngineKey_RightShift] = isKeyDown; break;
	case VK_RCONTROL: input.keyboard.keyState[EngineKey_RightCtrl] = isKeyDown; break;
	case VK_RMENU: input.keyboard.keyState[EngineKey_RightAlt] = isKeyDown; break;
	case VK_RWIN: input.keyboard.keyState[EngineKey_RightSuper] = isKeyDown; break;
	case VK_APPS: input.keyboard.keyState[EngineKey_Menu] = isKeyDown; break;
	case '0': input.keyboard.keyState[EngineKey_0] = isKeyDown; break;
	case '1': input.keyboard.keyState[EngineKey_1] = isKeyDown; break;
	case '2': input.keyboard.keyState[EngineKey_2] = isKeyDown; break;
	case '3': input.keyboard.keyState[EngineKey_3] = isKeyDown; break;
	case '4': input.keyboard.keyState[EngineKey_4] = isKeyDown; break;
	case '5': input.keyboard.keyState[EngineKey_5] = isKeyDown; break;
	case '6': input.keyboard.keyState[EngineKey_6] = isKeyDown; break;
	case '7': input.keyboard.keyState[EngineKey_7] = isKeyDown; break;
	case '8': input.keyboard.keyState[EngineKey_8] = isKeyDown; break;
	case '9': input.keyboard.keyState[EngineKey_9] = isKeyDown; break;
	case 'A': input.keyboard.keyState[EngineKey_A] = isKeyDown; break;
	case 'B': input.keyboard.keyState[EngineKey_B] = isKeyDown; break;
	case 'C': input.keyboard.keyState[EngineKey_C] = isKeyDown; break;
	case 'D': input.keyboard.keyState[EngineKey_D] = isKeyDown; break;
	case 'E': input.keyboard.keyState[EngineKey_E] = isKeyDown; break;
	case 'F': input.keyboard.keyState[EngineKey_F] = isKeyDown; break;
	case 'G': input.keyboard.keyState[EngineKey_G] = isKeyDown; break;
	case 'H': input.keyboard.keyState[EngineKey_H] = isKeyDown; break;
	case 'I': input.keyboard.keyState[EngineKey_I] = isKeyDown; break;
	case 'J': input.keyboard.keyState[EngineKey_J] = isKeyDown; break;
	case 'K': input.keyboard.keyState[EngineKey_K] = isKeyDown; break;
	case 'L': input.keyboard.keyState[EngineKey_L] = isKeyDown; break;
	case 'M': input.keyboard.keyState[EngineKey_M] = isKeyDown; break;
	case 'N': input.keyboard.keyState[EngineKey_N] = isKeyDown; break;
	case 'O': input.keyboard.keyState[EngineKey_O] = isKeyDown; break;
	case 'P': input.keyboard.keyState[EngineKey_P] = isKeyDown; break;
	case 'Q': input.keyboard.keyState[EngineKey_Q] = isKeyDown; break;
	case 'R': input.keyboard.keyState[EngineKey_R] = isKeyDown; break;
	case 'S': input.keyboard.keyState[EngineKey_S] = isKeyDown; break;
	case 'T': input.keyboard.keyState[EngineKey_T] = isKeyDown; break;
	case 'U': input.keyboard.keyState[EngineKey_U] = isKeyDown; break;
	case 'V': input.keyboard.keyState[EngineKey_V] = isKeyDown; break;
	case 'W': input.keyboard.keyState[EngineKey_W] = isKeyDown; break;
	case 'X': input.keyboard.keyState[EngineKey_X] = isKeyDown; break;
	case 'Y': input.keyboard.keyState[EngineKey_Y] = isKeyDown; break;
	case 'Z': input.keyboard.keyState[EngineKey_Z] = isKeyDown; break;
	case VK_F1: input.keyboard.keyState[EngineKey_F1] = isKeyDown; break;
	case VK_F2: input.keyboard.keyState[EngineKey_F2] = isKeyDown; break;
	case VK_F3: input.keyboard.keyState[EngineKey_F3] = isKeyDown; break;
	case VK_F4: input.keyboard.keyState[EngineKey_F4] = isKeyDown; break;
	case VK_F5: input.keyboard.keyState[EngineKey_F5] = isKeyDown; break;
	case VK_F6: input.keyboard.keyState[EngineKey_F6] = isKeyDown; break;
	case VK_F7: input.keyboard.keyState[EngineKey_F7] = isKeyDown; break;
	case VK_F8: input.keyboard.keyState[EngineKey_F8] = isKeyDown; break;
	case VK_F9: input.keyboard.keyState[EngineKey_F9] = isKeyDown; break;
	case VK_F10: input.keyboard.keyState[EngineKey_F10] = isKeyDown; break;
	case VK_F11: input.keyboard.keyState[EngineKey_F11] = isKeyDown; break;
	case VK_F12: input.keyboard.keyState[EngineKey_F12] = isKeyDown; break;
	case VK_F13: input.keyboard.keyState[EngineKey_F13] = isKeyDown; break;
	case VK_F14: input.keyboard.keyState[EngineKey_F14] = isKeyDown; break;
	case VK_F15: input.keyboard.keyState[EngineKey_F15] = isKeyDown; break;
	case VK_F16: input.keyboard.keyState[EngineKey_F16] = isKeyDown; break;
	case VK_F17: input.keyboard.keyState[EngineKey_F17] = isKeyDown; break;
	case VK_F18: input.keyboard.keyState[EngineKey_F18] = isKeyDown; break;
	case VK_F19: input.keyboard.keyState[EngineKey_F19] = isKeyDown; break;
	case VK_F20: input.keyboard.keyState[EngineKey_F20] = isKeyDown; break;
	case VK_F21: input.keyboard.keyState[EngineKey_F21] = isKeyDown; break;
	case VK_F22: input.keyboard.keyState[EngineKey_F22] = isKeyDown; break;
	case VK_F23: input.keyboard.keyState[EngineKey_F23] = isKeyDown; break;
	case VK_F24: input.keyboard.keyState[EngineKey_F24] = isKeyDown; break;
	case VK_BROWSER_BACK: input.keyboard.keyState[EngineKey_AppBack] = isKeyDown; break;
	case VK_BROWSER_FORWARD: input.keyboard.keyState[EngineKey_AppForward] = isKeyDown; break;
	default: input.keyboard.keyState[EngineKey_None] = isKeyDown; break;
	}
}


void Win32Event::onKeyDown(WPARAM wParam)
{
	setKeyState(wParam, true);
}

void Win32Event::onKeyUp(WPARAM wParam)
{
	setKeyState(wParam, false);
}

void Win32Event::onMouseWheel(WPARAM wParam)
{
	InputManager& input = InputManager::getInstance();
	input.mouse.wheelDelta = GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
}

void Win32Event::onLeftMouseButtonDown(LPARAM lParam)
{
	InputManager& input = InputManager::getInstance();
	input.mouse.isLeftMouseButtonDown = true;
	input.mouse.posLeftButtonClick.x = GET_X_LPARAM(lParam);
	input.mouse.posLeftButtonClick.y = GET_Y_LPARAM(lParam);
}

void Win32Event::onMiddleMouseButtonDown(LPARAM lParam)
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

