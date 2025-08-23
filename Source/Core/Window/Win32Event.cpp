#include "Win32Event.h"

#include <stdio.h>

#include <Core/App/App.h>
#include <Core/EngineMacros.hpp>
#include <Core/Window/Input.h>
#include <Core/Window/Window.h>
#include <ThirdParty/imgui/backends/imgui_impl_win32.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static LONG s_MinClientWidth = 400;
static LONG s_MinClientHeight = 400;

LRESULT CALLBACK Win32Event::HandleEvents(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam))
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
		m_hwnd = hWnd;
	}

	auto app = reinterpret_cast<App*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));

	InputManager& input = InputManager::Get();

	switch (uMsg)
	{
		case WM_CREATE:
		if (lParam)
		{
			auto params = reinterpret_cast<LPCREATESTRUCTW>(lParam);
			SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(params->lpCreateParams));
		}
		break;

		case WM_GETMINMAXINFO: 
		{
			MINMAXINFO* mmi = (MINMAXINFO*)lParam;
			mmi->ptMinTrackSize.x = s_MinClientWidth; // Minimum width
			mmi->ptMinTrackSize.y = s_MinClientHeight; // Minimum height
		}
		break;
		case WM_PAINT:
		{
			PAINTSTRUCT ps;
			BeginPaint(hWnd, &ps);
			EndPaint(hWnd, &ps);
		}
		break;
		case WM_CLOSE:
		{
			OnClose();
			return 0;
		}
		break;
		case WM_LBUTTONDOWN:
		{
			input.mouse.isLeftMouseButtonDown = true;
			input.mouse.posLeftButtonClick.x = GET_X_LPARAM(lParam);
			input.mouse.posLeftButtonClick.y = GET_Y_LPARAM(lParam);

			app->OnLeftMouseButtonDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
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
			app->OnMiddleMouseButtonDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
		}
		break;
		case WM_RBUTTONDOWN:
		{
			input.mouse.isRightMouseButtonDown = true;
			app->OnRightMouseButtonDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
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
			app->OnMouseMove(input.mouse.posCursorClient.x, input.mouse.posCursorClient.y);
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
				GetClientRect(hWnd, &rc);
				app->OnWindowSizeChanged(rc.right - rc.left, rc.bottom - rc.top);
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
					app->OnSuspend();
				}
			}
			else if (s_IsMinimized)
			{
				s_IsMinimized = false;
				app->OnResume();
			}
			else if (wParam == SIZE_MAXIMIZED)
			{
				RECT rc;
				GetClientRect(hWnd, &rc);
				app->OnWindowSizeChanged(rc.right - rc.left, rc.bottom - rc.top);
				s_IsMaximized = true;
			}
			else if (wParam == SIZE_RESTORED)
			{
				if (s_IsMaximized)
				{
					RECT rc;
					GetClientRect(hWnd, &rc);
					app->OnWindowSizeChanged(rc.right - rc.left, rc.bottom - rc.top);
					s_IsMaximized = false;
				}
			}
		}
		break;
		case WM_KEYDOWN:
		{
            OnKeyDown(wParam);
		}
		break;
		case WM_KEYUP:
		{
			OnKeyUp(wParam);
		};
		break;
		case WM_MOUSEWHEEL:
		{
			OnMouseWheel(wParam);
			app->OnMouseWheel(GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA);
		};
		break;
	}
	
	return DefWindowProcA(hWnd, uMsg, wParam, lParam);
}

void Win32Event::OnClose()
{
	DestroyWindow(m_hwnd);
	PostQuitMessage(0);
}

void Win32Event::OnMouseMove(LPARAM lParam)
{
	UNUSED_PARAMETER(lParam);
}

void Win32Event::OnWindowSizeChanged(LPARAM lParam)
{
	UNUSED_PARAMETER(lParam);
}

void Win32Event::SetKeyState(WPARAM wParam, bool isKeyDown)
{
	InputManager& input = InputManager::Get();

	switch (wParam)
	{
	case VK_TAB: input.keyboard.keyState[(int)EngineKey::Tab] = isKeyDown; break;
	case VK_LEFT: input.keyboard.keyState[(int)EngineKey::LeftArrow] = isKeyDown; break;
	case VK_RIGHT: input.keyboard.keyState[(int)EngineKey::RightArrow] = isKeyDown; break;
	case VK_UP: input.keyboard.keyState[(int)EngineKey::UpArrow] = isKeyDown; break;
	case VK_DOWN: input.keyboard.keyState[(int)EngineKey::DownArrow] = isKeyDown; break;
	case VK_PRIOR: input.keyboard.keyState[(int)EngineKey::PageUp] = isKeyDown; break;
	case VK_NEXT: input.keyboard.keyState[(int)EngineKey::PageDown] = isKeyDown; break;
	case VK_HOME: input.keyboard.keyState[(int)EngineKey::Home] = isKeyDown; break;
	case VK_END: input.keyboard.keyState[(int)EngineKey::End] = isKeyDown; break;
	case VK_INSERT: input.keyboard.keyState[(int)EngineKey::Insert] = isKeyDown; break;
	case VK_DELETE: input.keyboard.keyState[(int)EngineKey::Delete] = isKeyDown; break;
	case VK_BACK: input.keyboard.keyState[(int)EngineKey::Backspace] = isKeyDown; break;
	case VK_SPACE: input.keyboard.keyState[(int)EngineKey::Space] = isKeyDown; break;
	case VK_RETURN: input.keyboard.keyState[(int)EngineKey::Enter] = isKeyDown; break;
	case VK_ESCAPE: input.keyboard.keyState[(int)EngineKey::Escape] = isKeyDown; break;
	case VK_OEM_7: input.keyboard.keyState[(int)EngineKey::Apostrophe] = isKeyDown; break;
	case VK_OEM_COMMA: input.keyboard.keyState[(int)EngineKey::Comma] = isKeyDown; break;
	case VK_OEM_MINUS: input.keyboard.keyState[(int)EngineKey::Minus] = isKeyDown; break;
	case VK_OEM_PERIOD: input.keyboard.keyState[(int)EngineKey::Period] = isKeyDown; break;
	case VK_OEM_2: input.keyboard.keyState[(int)EngineKey::Slash] = isKeyDown; break;
	case VK_OEM_1: input.keyboard.keyState[(int)EngineKey::Semicolon] = isKeyDown; break;
	case VK_OEM_PLUS: input.keyboard.keyState[(int)EngineKey::Equal] = isKeyDown; break;
	case VK_OEM_4: input.keyboard.keyState[(int)EngineKey::LeftBracket] = isKeyDown; break;
	case VK_OEM_5: input.keyboard.keyState[(int)EngineKey::Backslash] = isKeyDown; break;
	case VK_OEM_6: input.keyboard.keyState[(int)EngineKey::RightBracket] = isKeyDown; break;
	case VK_OEM_3: input.keyboard.keyState[(int)EngineKey::GraveAccent] = isKeyDown; break;
	case VK_CAPITAL: input.keyboard.keyState[(int)EngineKey::CapsLock] = isKeyDown; break;
	case VK_SCROLL: input.keyboard.keyState[(int)EngineKey::ScrollLock] = isKeyDown; break;
	case VK_NUMLOCK: input.keyboard.keyState[(int)EngineKey::NumLock] = isKeyDown; break;
	case VK_SNAPSHOT: input.keyboard.keyState[(int)EngineKey::PrintScreen] = isKeyDown; break;
	case VK_PAUSE: input.keyboard.keyState[(int)EngineKey::Pause] = isKeyDown; break;
	case VK_NUMPAD0: input.keyboard.keyState[(int)EngineKey::Keypad0] = isKeyDown; break;
	case VK_NUMPAD1: input.keyboard.keyState[(int)EngineKey::Keypad1] = isKeyDown; break;
	case VK_NUMPAD2: input.keyboard.keyState[(int)EngineKey::Keypad2] = isKeyDown; break;
	case VK_NUMPAD3: input.keyboard.keyState[(int)EngineKey::Keypad3] = isKeyDown; break;
	case VK_NUMPAD4: input.keyboard.keyState[(int)EngineKey::Keypad4] = isKeyDown; break;
	case VK_NUMPAD5: input.keyboard.keyState[(int)EngineKey::Keypad5] = isKeyDown; break;
	case VK_NUMPAD6: input.keyboard.keyState[(int)EngineKey::Keypad6] = isKeyDown; break;
	case VK_NUMPAD7: input.keyboard.keyState[(int)EngineKey::Keypad7] = isKeyDown; break;
	case VK_NUMPAD8: input.keyboard.keyState[(int)EngineKey::Keypad8] = isKeyDown; break;
	case VK_NUMPAD9: input.keyboard.keyState[(int)EngineKey::Keypad9] = isKeyDown; break;
	case VK_DECIMAL: input.keyboard.keyState[(int)EngineKey::KeypadDecimal] = isKeyDown; break;
	case VK_DIVIDE: input.keyboard.keyState[(int)EngineKey::KeypadDivide] = isKeyDown; break;
	case VK_MULTIPLY: input.keyboard.keyState[(int)EngineKey::KeypadMultiply] = isKeyDown; break;
	case VK_SUBTRACT: input.keyboard.keyState[(int)EngineKey::KeypadSubtract] = isKeyDown; break;
	case VK_ADD: input.keyboard.keyState[(int)EngineKey::KeypadAdd] = isKeyDown; break;
		//case IM_VK_KEYPAD_ENTER: input.keyboard.keyState[(int)EngineKey::KeypadEnter] = isKeyDown; break;
	case VK_LSHIFT: input.keyboard.keyState[(int)EngineKey::LeftShift] = isKeyDown; break;
	case VK_SHIFT: input.keyboard.keyState[(int)EngineKey::ModShift] = isKeyDown; break;
	case VK_LCONTROL: input.keyboard.keyState[(int)EngineKey::LeftCtrl] = isKeyDown; break;
	case VK_LMENU: input.keyboard.keyState[(int)EngineKey::LeftAlt] = isKeyDown; break;
	case VK_LWIN: input.keyboard.keyState[(int)EngineKey::LeftSuper] = isKeyDown; break;
	case VK_RSHIFT: input.keyboard.keyState[(int)EngineKey::RightShift] = isKeyDown; break;
	case VK_RCONTROL: input.keyboard.keyState[(int)EngineKey::RightCtrl] = isKeyDown; break;
	case VK_RMENU: input.keyboard.keyState[(int)EngineKey::RightAlt] = isKeyDown; break;
	case VK_RWIN: input.keyboard.keyState[(int)EngineKey::RightSuper] = isKeyDown; break;
	case VK_APPS: input.keyboard.keyState[(int)EngineKey::Menu] = isKeyDown; break;
	case '0': input.keyboard.keyState[(int)EngineKey::NUM_0] = isKeyDown; break;
	case '1': input.keyboard.keyState[(int)EngineKey::NUM_1] = isKeyDown; break;
	case '2': input.keyboard.keyState[(int)EngineKey::NUM_2] = isKeyDown; break;
	case '3': input.keyboard.keyState[(int)EngineKey::NUM_3] = isKeyDown; break;
	case '4': input.keyboard.keyState[(int)EngineKey::NUM_4] = isKeyDown; break;
	case '5': input.keyboard.keyState[(int)EngineKey::NUM_5] = isKeyDown; break;
	case '6': input.keyboard.keyState[(int)EngineKey::NUM_6] = isKeyDown; break;
	case '7': input.keyboard.keyState[(int)EngineKey::NUM_7] = isKeyDown; break;
	case '8': input.keyboard.keyState[(int)EngineKey::NUM_8] = isKeyDown; break;
	case '9': input.keyboard.keyState[(int)EngineKey::NUM_9] = isKeyDown; break;
	case 'A': input.keyboard.keyState[(int)EngineKey::A] = isKeyDown; break;
	case 'B': input.keyboard.keyState[(int)EngineKey::B] = isKeyDown; break;
	case 'C': input.keyboard.keyState[(int)EngineKey::C] = isKeyDown; break;
	case 'D': input.keyboard.keyState[(int)EngineKey::D] = isKeyDown; break;
	case 'E': input.keyboard.keyState[(int)EngineKey::E] = isKeyDown; break;
	case 'F': input.keyboard.keyState[(int)EngineKey::F] = isKeyDown; break;
	case 'G': input.keyboard.keyState[(int)EngineKey::G] = isKeyDown; break;
	case 'H': input.keyboard.keyState[(int)EngineKey::H] = isKeyDown; break;
	case 'I': input.keyboard.keyState[(int)EngineKey::I] = isKeyDown; break;
	case 'J': input.keyboard.keyState[(int)EngineKey::J] = isKeyDown; break;
	case 'K': input.keyboard.keyState[(int)EngineKey::K] = isKeyDown; break;
	case 'L': input.keyboard.keyState[(int)EngineKey::L] = isKeyDown; break;
	case 'M': input.keyboard.keyState[(int)EngineKey::M] = isKeyDown; break;
	case 'N': input.keyboard.keyState[(int)EngineKey::N] = isKeyDown; break;
	case 'O': input.keyboard.keyState[(int)EngineKey::O] = isKeyDown; break;
	case 'P': input.keyboard.keyState[(int)EngineKey::P] = isKeyDown; break;
	case 'Q': input.keyboard.keyState[(int)EngineKey::Q] = isKeyDown; break;
	case 'R': input.keyboard.keyState[(int)EngineKey::R] = isKeyDown; break;
	case 'S': input.keyboard.keyState[(int)EngineKey::S] = isKeyDown; break;
	case 'T': input.keyboard.keyState[(int)EngineKey::T] = isKeyDown; break;
	case 'U': input.keyboard.keyState[(int)EngineKey::U] = isKeyDown; break;
	case 'V': input.keyboard.keyState[(int)EngineKey::V] = isKeyDown; break;
	case 'W': input.keyboard.keyState[(int)EngineKey::W] = isKeyDown; break;
	case 'X': input.keyboard.keyState[(int)EngineKey::X] = isKeyDown; break;
	case 'Y': input.keyboard.keyState[(int)EngineKey::Y] = isKeyDown; break;
	case 'Z': input.keyboard.keyState[(int)EngineKey::Z] = isKeyDown; break;
	case VK_F1: input.keyboard.keyState[(int)EngineKey::F1] = isKeyDown; break;
	case VK_F2: input.keyboard.keyState[(int)EngineKey::F2] = isKeyDown; break;
	case VK_F3: input.keyboard.keyState[(int)EngineKey::F3] = isKeyDown; break;
	case VK_F4: input.keyboard.keyState[(int)EngineKey::F4] = isKeyDown; break;
	case VK_F5: input.keyboard.keyState[(int)EngineKey::F5] = isKeyDown; break;
	case VK_F6: input.keyboard.keyState[(int)EngineKey::F6] = isKeyDown; break;
	case VK_F7: input.keyboard.keyState[(int)EngineKey::F7] = isKeyDown; break;
	case VK_F8: input.keyboard.keyState[(int)EngineKey::F8] = isKeyDown; break;
	case VK_F9: input.keyboard.keyState[(int)EngineKey::F9] = isKeyDown; break;
	case VK_F10: input.keyboard.keyState[(int)EngineKey::F10] = isKeyDown; break;
	case VK_F11: input.keyboard.keyState[(int)EngineKey::F11] = isKeyDown; break;
	case VK_F12: input.keyboard.keyState[(int)EngineKey::F12] = isKeyDown; break;
	case VK_F13: input.keyboard.keyState[(int)EngineKey::F13] = isKeyDown; break;
	case VK_F14: input.keyboard.keyState[(int)EngineKey::F14] = isKeyDown; break;
	case VK_F15: input.keyboard.keyState[(int)EngineKey::F15] = isKeyDown; break;
	case VK_F16: input.keyboard.keyState[(int)EngineKey::F16] = isKeyDown; break;
	case VK_F17: input.keyboard.keyState[(int)EngineKey::F17] = isKeyDown; break;
	case VK_F18: input.keyboard.keyState[(int)EngineKey::F18] = isKeyDown; break;
	case VK_F19: input.keyboard.keyState[(int)EngineKey::F19] = isKeyDown; break;
	case VK_F20: input.keyboard.keyState[(int)EngineKey::F20] = isKeyDown; break;
	case VK_F21: input.keyboard.keyState[(int)EngineKey::F21] = isKeyDown; break;
	case VK_F22: input.keyboard.keyState[(int)EngineKey::F22] = isKeyDown; break;
	case VK_F23: input.keyboard.keyState[(int)EngineKey::F23] = isKeyDown; break;
	case VK_F24: input.keyboard.keyState[(int)EngineKey::F24] = isKeyDown; break;
	case VK_BROWSER_BACK: input.keyboard.keyState[(int)EngineKey::AppBack] = isKeyDown; break;
	case VK_BROWSER_FORWARD: input.keyboard.keyState[(int)EngineKey::AppForward] = isKeyDown; break;
	default: input.keyboard.keyState[(int)EngineKey::None] = isKeyDown; break;
	}
}


void Win32Event::OnKeyDown(WPARAM wParam)
{
	SetKeyState(wParam, true);
}

void Win32Event::OnKeyUp(WPARAM wParam)
{
	SetKeyState(wParam, false);
}

void Win32Event::OnMouseWheel(WPARAM wParam)
{
	InputManager& input = InputManager::Get();
	input.mouse.wheelDelta = GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
}

void Win32Event::OnLeftMouseButtonDown(LPARAM lParam)
{
	InputManager& input = InputManager::Get();
	input.mouse.posLeftButtonClick.x = GET_X_LPARAM(lParam);
	input.mouse.posLeftButtonClick.y = GET_Y_LPARAM(lParam);
}

void Win32Event::OnMiddleMouseButtonDown(LPARAM lParam)
{
	UNUSED_PARAMETER(lParam);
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

