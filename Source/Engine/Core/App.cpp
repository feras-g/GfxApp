#include "App.h"
#include <Engine/Core/App.h>
#include <Engine/Util/Timer.h>
#include <Engine/Util/Assert.hpp>
#include <Engine/Util/Logger.h>
#ifdef _WIN32
#include <Engine/Window/Win32Window.h>
#endif
#include <Engine/Window/Event.h>

#include <Engine/Graphics/GraphicsBackendVulkan.h>
#include <Engine/Core/EngineImGui.h>


void App::onSuspend()
{
    graphicsBackend->waitForIdleGPU();
    bInSuspend = true;
}

void App::onResume()
{
    bInSuspend = false;
}

void App::onWindowSizeChanged(uint32_t width, uint32_t height)
{
    LOG_INFO("Window Resized (w: {}, h: {})", width, height);
    graphicsBackend->genericSwapchain->desc.width  = std::max(1u, width);
    graphicsBackend->genericSwapchain->desc.height = std::max(1u, height);
}

void App::runMainLoop()
{
	while(!bQuit)
    {
        Event::getInstance().getEvents(bQuit);
        
        if (!bInSuspend)
        {
            update(1.0f);
            render();
        }
    }

    cleanup();
}

bool App::init(const char* appTitle)
{
    /* initializes basic systems used by the derived applications i.e window, inputs, timer ... */
    this->m_appTitle = appTitle;

    /* Logger */
    Logger::init("Engine");

    /* Graphics API */
    bool success = initGraphicsBackend();
    ENGINE_ASSERT(success);

    LOG_INFO("Initialized {} graphics backend", graphicsBackend->debugName);

    /* Window */
    success = initWindow();
    ENGINE_ASSERT(success);

    LOG_INFO("Initialized App subsystems");

    return true;
}

bool App::initGraphicsBackend()
{
#ifdef ENGINE_PLATFORM_VULKAN
    /* Graphics Backend */
    graphicsBackend = std::make_unique<GraphicsBackendVulkan>();
#endif // ENGINE_PLATFORM_VULKAN

    if (graphicsBackend->init() == false)
    {
        LOG_ERROR("Failed to initialize Graphics Backend. Quitting.");
        return false;
    }

    return true;
}

bool App::initWindow()
{
#ifdef _WIN32
    window = std::make_unique<Win32Window>();
#endif // ENGINE_PLATFORM_VULKAN

    WindowInfo windowInfo
    {
        .width = 1920,
        .height = 1080,
        .title = m_appTitle,
        .user_data = this
    };

    bool result = window->init(windowInfo);

    ENGINE_ASSERT(result);

    graphicsBackend->genericSwapchain = std::make_unique<Swapchain>();
    graphicsBackend->genericSwapchain->desc.width = windowInfo.width;
    graphicsBackend->genericSwapchain->desc.height = windowInfo.height;
    graphicsBackend->genericSwapchain->desc.format = Format::R8G8B8A8_UNORM;
    graphicsBackend->genericSwapchain->desc.colorSpace = ColorSpace::SRGB_NON_LINEAR;

    result = graphicsBackend->createSwapchain(graphicsBackend->genericSwapchain.get(), window->getHandle());
    ENGINE_ASSERT(result);

    return result;
}

void App::cleanup()
{
    graphicsBackend->cleanup();
}
