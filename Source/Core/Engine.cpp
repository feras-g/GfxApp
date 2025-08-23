#include "Engine.h"

#include <Core/App/App.h>

#ifdef _WIN32
	#include <Core/Window/Win32Window.h>
#endif 

#ifdef ENGINE_PLATFORM_VULKAN
	#include <Core/Graphics/RenderBackends/Vulkan/VulkanRenderBackend.h>
#endif // ENGINE_PLATFORM_VULKAN

#include <Core/Util/Logger.h>
#include <Core/Util/Timer.h>

void Engine::init(const char* title, App* pUserData)
{
	Logger::init("Engine");
	Timer::Init();

	initGraphicsBackend();
	initWindow(title, pUserData);

	LOG_INFO("Initialized Engine");
}

bool Engine::initWindow(const char* title, App* pUserData)
{
#ifdef _WIN32
	m_pWindow = std::make_unique<Win32Window>();
#endif

	WindowInfo windowInfo
	{
		.width = 1920,
		.height = 1080,
		.title = title,
		.user_data = pUserData
	};

	bool result = m_pWindow->init(windowInfo);

	ENGINE_ASSERT(result);

	m_pRenderBackend->swapchain = std::make_unique<Swapchain>();
	m_pRenderBackend->swapchain->debugName = "Swapchain";
	m_pRenderBackend->swapchain->desc.width = windowInfo.width;
	m_pRenderBackend->swapchain->desc.height = windowInfo.height;
	m_pRenderBackend->swapchain->desc.format = Format::R8G8B8A8_UNORM;
	m_pRenderBackend->swapchain->desc.colorSpace = ColorSpace::SRGB_NON_LINEAR;

	result = m_pRenderBackend->CreateSwapchain(*m_pRenderBackend->swapchain.get(), m_pWindow->getHandle());
	ENGINE_ASSERT(result);

	return result;
}

bool Engine::initGraphicsBackend()
{
#ifdef ENGINE_PLATFORM_VULKAN
	/* Graphics Backend */
	m_pRenderBackend = std::make_unique<VulkanRenderBackend>();
#endif // ENGINE_PLATFORM_VULKAN

	if (m_pRenderBackend->Init() == false)
	{
		LOG_ERROR("Failed to initialize Render Backend. Quitting.");
		return false;
	}

	LOG_INFO("Initialized {} Render Backend", m_pRenderBackend->debugName);

	return true;
}

RenderBackend& Engine::GetRenderBackendRef()
{
	return *m_pRenderBackend;
}

Window& Engine::GetWindowRef()
{
	return *m_pWindow;
}
