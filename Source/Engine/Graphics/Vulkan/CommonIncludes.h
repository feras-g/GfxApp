#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#ifdef _WIN32
#define VK_USE_PLATFORM_WIN32_KHR
#endif // _WIN32

#include <Engine/Core/PlatformDefinitions.h> // Must be included before any other header

#include <algorithm>
#include <array>
#include <string>
#include <span>
#include <memory>
#include <stdio.h>
#include <unordered_set>

#include <vulkan/vulkan.h>

#include <Engine/Graphics/GraphicsConstants.hpp>
#include <Engine/Graphics/GraphicsResources.hpp>
#include <Engine/Graphics/Components/RenderBackend.h>
#include <Engine/Graphics/Vulkan/VulkanGraphicsPipeline.h>
#include <Engine/Graphics/Vulkan/VulkanRenderDevice.h>
#include <Engine/Graphics/Vulkan/VulkanShader.h>
#include <Engine/Graphics/Vulkan/VulkanSwapchain.h>
#include <Engine/Graphics/Vulkan/VulkanTexture.h>

#include <Engine/Util/Assert.hpp>
#include <Engine/Util/Logger.h>

#endif // ENGINE_PLATFORM_VULKAN
