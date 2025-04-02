#include <Core/Util/Singleton.hpp>

#include <glm/vec2.hpp>

#ifdef _WIN32
#include <Core/Window/Win32Event.h>
#endif

enum EngineKey : int
{
	EngineKey_Tab,
	EngineKey_LeftArrow,
	EngineKey_RightArrow,
	EngineKey_UpArrow,
	EngineKey_DownArrow,
	EngineKey_PageUp,
	EngineKey_PageDown,
	EngineKey_Home,
	EngineKey_End,
	EngineKey_Insert,
	EngineKey_Delete,
	EngineKey_Backspace,
	EngineKey_Space,
	EngineKey_Enter,
	EngineKey_Escape,
	EngineKey_Apostrophe,
	EngineKey_Comma,
	EngineKey_Minus,
	EngineKey_Period,
	EngineKey_Slash,
	EngineKey_Semicolon,
	EngineKey_Equal,
	EngineKey_LeftBracket,
	EngineKey_Backslash,
	EngineKey_RightBracket,
	EngineKey_GraveAccent,
	EngineKey_CapsLock,
	EngineKey_ScrollLock,
	EngineKey_NumLock,
	EngineKey_PrintScreen,
	EngineKey_Pause,
	EngineKey_Keypad0,
	EngineKey_Keypad1,
	EngineKey_Keypad2,
	EngineKey_Keypad3,
	EngineKey_Keypad4,
	EngineKey_Keypad5,
	EngineKey_Keypad6,
	EngineKey_Keypad7,
	EngineKey_Keypad8,
	EngineKey_Keypad9,
	EngineKey_KeypadDecimal,
	EngineKey_KeypadDivide,
	EngineKey_KeypadMultiply,
	EngineKey_KeypadSubtract,
	EngineKey_KeypadAdd,
	EngineKey_KeypadEnter,
	EngineKey_LeftShift,
	EngineKey_LeftCtrl,
	EngineKey_LeftAlt,
	EngineKey_LeftSuper,
	EngineKey_RightShift,
	EngineKey_RightCtrl,
	EngineKey_RightAlt,
	EngineKey_RightSuper,
	EngineKey_Menu,
	EngineKey_0,
	EngineKey_1,
	EngineKey_2,
	EngineKey_3,
	EngineKey_4,
	EngineKey_5,
	EngineKey_6,
	EngineKey_7,
	EngineKey_8,
	EngineKey_9,
	EngineKey_A,
	EngineKey_B,
	EngineKey_C,
	EngineKey_D,
	EngineKey_E,
	EngineKey_F,
	EngineKey_G,
	EngineKey_H,
	EngineKey_I,
	EngineKey_J,
	EngineKey_K,
	EngineKey_L,
	EngineKey_M,
	EngineKey_N,
	EngineKey_O,
	EngineKey_P,
	EngineKey_Q,
	EngineKey_R,
	EngineKey_S,
	EngineKey_T,
	EngineKey_U,
	EngineKey_V,
	EngineKey_W,
	EngineKey_X,
	EngineKey_Y,
	EngineKey_Z,
	EngineKey_F1,
	EngineKey_F2,
	EngineKey_F3,
	EngineKey_F4,
	EngineKey_F5,
	EngineKey_F6,
	EngineKey_F7,
	EngineKey_F8,
	EngineKey_F9,
	EngineKey_F10,
	EngineKey_F11,
	EngineKey_F12,
	EngineKey_F13,
	EngineKey_F14,
	EngineKey_F15,
	EngineKey_F16,
	EngineKey_F17,
	EngineKey_F18,
	EngineKey_F19,
	EngineKey_F20,
	EngineKey_F21,
	EngineKey_F22,
	EngineKey_F23,
	EngineKey_F24,
	EngineKey_AppBack,
	EngineKey_AppForward,
	EngineKey_None,
	EngineKey_ModShift,
	EngineKey_Count,
};

struct MouseInput
{
	glm::ivec2 posCursorClient;
	glm::ivec2 posLeftButtonClick;

	int wheelDelta = 0;
	bool isLeftMouseButtonDown = false;
	bool isMiddleMouseButtonDown = false;
	bool isRightMouseButtonDown = false;
};

struct KeyboardInput
{
	bool keyState[EngineKey_Count];
};

class InputManager : public Singleton<InputManager>
{
public:
	bool IsKeyDown(EngineKey key) { return keyboard.keyState[key]; }
	bool IsLeftMouseButtonDown() { return mouse.isLeftMouseButtonDown; }
	bool IsMiddleMouseButtonDown() { return mouse.isMiddleMouseButtonDown; }
	bool IsRightMouseButtonDown() { return mouse.isRightMouseButtonDown; }

	glm::ivec2 PosMouseCursorClient() { return mouse.posCursorClient; }
	glm::ivec2 PosLeftMouseButtonClick() { return mouse.posLeftButtonClick; }

#ifdef _WIN32
	friend Win32Event;
#endif
private:
	MouseInput mouse;
	KeyboardInput keyboard;
};

