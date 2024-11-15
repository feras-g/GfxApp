#include "App.h"
#include <Core/App/App.h>
#include <Core/Util/Timer.h>
#include <Core/Util/Assert.hpp>
#include <Core/Util/Logger.h>
#ifdef _WIN32
#include <Core/Window/Win32Window.h>
#endif
#include <Core/Window/Event.h>

#include <Core/Graphics/Vulkan/VulkanRenderBackend.h>
#include <Core/EngineImGui.h>


void App::onSuspend()
{
    pRenderBackend->waitIdleGPU();
    bInSuspend = true;
}

void App::onResume()
{
    bInSuspend = false;
}

void App::onWindowSizeChanged(uint32_t width, uint32_t height)
{
    LOG_INFO("Window Resized (w: {}, h: {})", width, height);
    const uint32_t clamped_width = std::max(1u, width);
    const uint32_t clamped_height = std::max(1u, height);

    pRenderBackend->prevSwapchain->desc.width  = clamped_width;
    pRenderBackend->prevSwapchain->desc.height = clamped_height;
    pWindow->info.width = clamped_width;
    pWindow->info.height = clamped_height;
    pWindow->setAspectRatio((float)clamped_width/height);
}

void App::onMouseMove(uint32_t x, uint32_t y)
{

}

void App::onLeftMouseButtonDown(uint32_t x, uint32_t y)
{

}

void App::onMiddleMouseButtonDown(uint32_t x, uint32_t y)
{
}

void App::onRightMouseButtonDown(uint32_t x, uint32_t y)
{

}

void App::onMouseWheel(int zDelta)
{
}


void App::runMainLoop()
{
	while(!bQuit)
    {
        Event::getInstance().getEvents(bQuit);
        
        if (!bInSuspend)
        {
            const double cpuFrameDeltaTime = Timer::getTime() - lastCpuFrameTime;
            const double start = Timer::getTime();
            update(cpuFrameDeltaTime);
            const double end = Timer::getTime();
            lastCpuFrameTime = end - start;
            render();
        }
    }

    pRenderBackend->waitIdleGPU();
    cleanup();
    App::cleanup();
}

bool App::init(const char* appTitle)
{
    /* initializes basic systems used by the derived applications i.e window, inputs, timer ... */
    this->m_appTitle = appTitle;

    /* Logger */
    Logger::init("Engine");

    /* Timer */
    Timer::init();

    /* Graphics API */
    bool success = initGraphicsBackend();
    ENGINE_ASSERT(success);

    LOG_INFO("Initialized {} Render Backend", pRenderBackend->debugName);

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
    pRenderBackend = std::make_unique<VulkanRenderBackend>();
#endif // ENGINE_PLATFORM_VULKAN

    if (pRenderBackend->init() == false)
    {
        LOG_ERROR("Failed to initialize Render Backend. Quitting.");
        return false;
    }

    return true;
}

bool App::initWindow()
{
#ifdef _WIN32
    pWindow = std::make_unique<Win32Window>();
#endif // ENGINE_PLATFORM_VULKAN

    WindowInfo windowInfo
    {
        .width = 1920,
        .height = 1080,
        .title = m_appTitle,
        .user_data = this
    };

    bool result = pWindow->init(windowInfo);

    ENGINE_ASSERT(result);

    pRenderBackend->prevSwapchain = std::make_unique<Swapchain>();
    pRenderBackend->prevSwapchain->desc.width = windowInfo.width;
    pRenderBackend->prevSwapchain->desc.height = windowInfo.height;
    pRenderBackend->prevSwapchain->desc.format = Format::R8G8B8A8_UNORM;
    pRenderBackend->prevSwapchain->desc.colorSpace = ColorSpace::SRGB_NON_LINEAR;

    result = pRenderBackend->createSwapchain(*pRenderBackend->prevSwapchain.get(), pWindow->getHandle());
    ENGINE_ASSERT(result);

    return result;
}

void App::cleanup()
{
    pRenderBackend->cleanup();
}
