#include <Core/Util/Singleton.hpp>

#include <glm/vec2.hpp>

#ifdef _WIN32
#include <Core/Window/Win32Event.h>
#endif

enum class EngineKey : int
{
	Tab,
	LeftArrow,
	RightArrow,
	UpArrow,
	DownArrow,
	PageUp,
	PageDown,
	Home,
	End,
	Insert,
	Delete,
	Backspace,
	Space,
	Enter,
	Escape,
	Apostrophe,
	Comma,
	Minus,
	Period,
	Slash,
	Semicolon,
	Equal,
	LeftBracket,
	Backslash,
	RightBracket,
	GraveAccent,
	CapsLock,
	ScrollLock,
	NumLock,
	PrintScreen,
	Pause,
	Keypad0,
	Keypad1,
	Keypad2,
	Keypad3,
	Keypad4,
	Keypad5,
	Keypad6,
	Keypad7,
	Keypad8,
	Keypad9,
	KeypadDecimal,
	KeypadDivide,
	KeypadMultiply,
	KeypadSubtract,
	KeypadAdd,
	KeypadEnter,
	LeftShift,
	LeftCtrl,
	LeftAlt,
	LeftSuper,
	RightShift,
	RightCtrl,
	RightAlt,
	RightSuper,
	Menu,
	NUM_0,
	NUM_1,
	NUM_2,
	NUM_3,
	NUM_4,
	NUM_5,
	NUM_6,
	NUM_7,
	NUM_8,
	NUM_9,
	A,
	B,
	C,
	D,
	E,
	F,
	G,
	H,
	I,
	J,
	K,
	L,
	M,
	N,
	O,
	P,
	Q,
	R,
	S,
	T,
	U,
	V,
	W,
	X,
	Y,
	Z,
	F1,
	F2,
	F3,
	F4,
	F5,
	F6,
	F7,
	F8,
	F9,
	F10,
	F11,
	F12,
	F13,
	F14,
	F15,
	F16,
	F17,
	F18,
	F19,
	F20,
	F21,
	F22,
	F23,
	F24,
	AppBack,
	AppForward,
	None,
	ModShift,
	Count,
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
	bool keyState[(int)EngineKey::Count];
};

class InputManager : public Singleton<InputManager>
{
public:
	bool IsKeyDown(EngineKey key) { return keyboard.keyState[(int)key]; }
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

