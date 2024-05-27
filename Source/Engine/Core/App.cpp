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
    graphicsBackend->swapchain->desc.width  = std::max(1u, width);
    graphicsBackend->swapchain->desc.height = std::max(1u, height);
}

void App::run_main_loop()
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

bool App::init(const char* appName)
{
    /* initializes basic systems used by the derived applications i.e window, inputs, timer ... */

    this->appName = appName;

    /* Logger */
    Logger::init("Engine");

    /* Graphics API */
    initGraphicsBackend();

    LOG_INFO("Initialized Graphics Backend ({})", graphicsBackend->debugName);

    /* Window */
    initWindow();

    LOG_INFO("Initialized App subsystems");

    return true;
}

bool App::initGraphicsBackend()
{
#ifdef ENGINE_CONFIG_VULKAN
    /* Graphics Backend */
    graphicsBackend = std::make_unique<GraphicsBackendVulkan>();
#endif // ENGINE_CONFIG_VULKAN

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
#endif // ENGINE_CONFIG_VULKAN

    WindowInfo windowInfo
    {
        .width = 1920,
        .height = 1080,
        .title = appName,
        .user_data = this
    };

    ENGINE_ASSERT(window->init(windowInfo));

    graphicsBackend->swapchain = std::make_unique<Swapchain>();
    graphicsBackend->swapchain->desc.width = windowInfo.width;
    graphicsBackend->swapchain->desc.height = windowInfo.height;
    graphicsBackend->swapchain->desc.format = Format::R8G8B8A8_UNORM;
    graphicsBackend->swapchain->desc.colorSpace = ColorSpace::SRGB_NON_LINEAR;

    ENGINE_ASSERT(graphicsBackend.get());
    ENGINE_ASSERT(graphicsBackend->createSwapchain(graphicsBackend->swapchain.get(), window->getHandle()));

    return true;
}

void App::cleanup()
{
    graphicsBackend->cleanup();
}
