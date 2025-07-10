#include "App.h"
#include <Core/App/App.h>
#include <Core/Util/Timer.h>
#include <Core/Util/Assert.hpp>
#include <Core/Util/Logger.h>
#ifdef _WIN32
#include <Core/Window/Win32Window.h>
#endif
#include <Core/Window/Event.h>

#include <Core/Graphics/RenderBackends/Vulkan/VulkanRenderBackend.h>
#include <Core/UIManager.h>
#include <Core/EngineConfig.hpp>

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
        Event::Get().getEvents(bQuit);

        if (!bInSuspend)
        {
            const float frameDeltaTimeMs = static_cast<float>(Timer::getTimeMs() - m_LastFrameCpuTimeMs);
            const float start = static_cast<float>(Timer::getTimeMs());
            Update(frameDeltaTimeMs, start);
            Render();
            m_LastFrameCpuTimeMs = float(Timer::getTimeMs() - start);
        }
    }

    m_pEngine->GetRenderBackendRef().WaitIdleGPU();
    Cleanup();
}

void App::onSuspend()
{
    m_pEngine->GetRenderBackendRef().WaitIdleGPU();
    bInSuspend = true;
}

void App::onResume()
{
    bInSuspend = false;
}

void App::OnWindowSizeChanged(uint32_t width, uint32_t height)
{
    LOG_INFO("Window Resized (w: {}, h: {})", width, height);
    const uint32_t clamped_width = std::max(1u, width);
    const uint32_t clamped_height = std::max(1u, height);

    m_pEngine->GetRenderBackendRef().swapchain->desc.width = clamped_width;
    m_pEngine->GetRenderBackendRef().swapchain->desc.height = clamped_height;
    m_pEngine->getWindowRef().info.width = clamped_width;
    m_pEngine->getWindowRef().info.height = clamped_height;
    m_pEngine->getWindowRef().setAspectRatio((float)clamped_width / height);
}

void App::Update(float deltaTimeMs, float timeMs)
{
    m_LastFrameCpuTimeMs = deltaTimeMs;
    m_TimeMs = timeMs;
}

void App::Cleanup()
{
    m_pEngine->GetRenderBackendRef().Cleanup();
}
