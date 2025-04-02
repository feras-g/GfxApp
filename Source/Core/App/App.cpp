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
#include <Core/Config.hpp>

bool App::init(const char* appTitle)
{
    /* initializes basic systems used by the derived applications i.e window, inputs, timer ... */
    m_appTitle = appTitle;
    m_pEngine = std::make_unique<Engine>(); 
    m_pEngine->init(appTitle, this);
    return true;
}

void App::runMainLoop()
{
    while (!bQuit)
    {
        Event::getInstance().getEvents(bQuit);

        if (!bInSuspend)
        {
            const double cpuFrameDeltaTime = Timer::getTime() - lastCpuFrameTime;
            const double start = Timer::getTime();
            update(cpuFrameDeltaTime * 0.001, start * 0.001);
            const double end = Timer::getTime();
            lastCpuFrameTime = end - start;
            render();
        }
    }

    m_pEngine->getRenderBackendRef().waitIdleGPU();
    cleanup();
}

void App::onSuspend()
{
    m_pEngine->getRenderBackendRef().waitIdleGPU();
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

    m_pEngine->getRenderBackendRef().swapchain->desc.width = clamped_width;
    m_pEngine->getRenderBackendRef().swapchain->desc.height = clamped_height;
    m_pEngine->getWindowRef().info.width = clamped_width;
    m_pEngine->getWindowRef().info.height = clamped_height;
    m_pEngine->getWindowRef().setAspectRatio((float)clamped_width / height);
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

void App::cleanup()
{
    m_pEngine->getRenderBackendRef().cleanup();
}
