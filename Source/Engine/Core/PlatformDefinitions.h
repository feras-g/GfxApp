#pragma once

#ifdef _WIN32
	#define NOMINMAX
	#include <windows.h>
	#include <WinUser.h>
	using WindowHandle = HWND;
#endif // _WIN32

#ifdef _DEBUG
	#ifdef _WIN32
		#define ENGINE_DEBUG_BREAK() __debugbreak();
	#endif // _WIN32
#else
	#define ENGINE_DEBUG_BREAK()
#endif // _DEBUG
