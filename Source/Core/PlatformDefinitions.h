#pragma once

#ifdef _WIN32
	#define NOMINMAX
	#include <windows.h>
	#include <WinUser.h>
	using WindowHandle = HWND;
	
#ifdef ENGINE_PLATFORM_VULKAN
	#define VK_USE_PLATFORM_WIN32_KHR
	#include <vulkan/vulkan.h>
#endif
#endif // _WIN32
