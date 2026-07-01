#ifndef GFXAPP_CORE_INCLUDE_ENGINE_PLATFORMDEFINITIONS_HPP
#define GFXAPP_CORE_INCLUDE_ENGINE_PLATFORMDEFINITIONS_HPP

#ifdef _WIN32
	#define NOMINMAX
	#include <windows.h>
	#include <WinUser.h>
	using WindowHandle = HWND;
	
#ifdef ENGINE_PLATFORM_VULKAN
	#define VK_USE_PLATFORM_WIN32_KHR
	#include <vulkan/vulkan.hpp>
#endif
#endif // _WIN32

#endif  // GFXAPP_CORE_INCLUDE_ENGINE_PLATFORMDEFINITIONS_HPP
