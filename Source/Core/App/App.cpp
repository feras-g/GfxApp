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

bool App::Init(const char* appTitle)
{
    /* initializes basic systems used by the derived applications i.e window, inputs, timer ... */
    m_appTitle = appTitle;
    m_pEngine = std::make_unique<Engine>(); 
    m_pEngine->init(appTitle, this);
    return true;
}

void App::Run()
{
    while (!bQuit)
    {
        if (!bIsSuspended)
        {
            Event::Get().getEvents(bQuit);
            float start = static_cast<float>(Timer::GetTimeMs());
            m_DeltaTimeMs = start - m_LastFrameStart;
            m_LastFrameStart = start;
            Update(m_DeltaTimeMs, start);
            Render();
            const float end = static_cast<float>(Timer::GetTimeMs());
        }
    }

    m_pEngine->GetRenderBackendRef().WaitIdleGPU();
    Cleanup();
}

void App::OnSuspend()
{
    m_pEngine->GetRenderBackendRef().WaitIdleGPU();
    bIsSuspended = true;
}

void App::OnResume()
{
    bIsSuspended = false;
}

void App::OnWindowSizeChanged(uint32_t width, uint32_t height)
{
    LOG_INFO("Window Resized (w: {}, h: {})", width, height);
    const uint32_t clamped_width = std::max(1u, width);
    const uint32_t clamped_height = std::max(1u, height);

    m_pEngine->GetRenderBackendRef().swapchain->desc.width = clamped_width;
    m_pEngine->GetRenderBackendRef().swapchain->desc.height = clamped_height;
    m_pEngine->GetWindowRef().info.width = clamped_width;
    m_pEngine->GetWindowRef().info.height = clamped_height;
    m_pEngine->GetWindowRef().SetAspectRatio((float)clamped_width / height);
}

void App::Update(float deltaTimeMs, float timeMs)
{
    m_DeltaTimeMs = deltaTimeMs;
    m_TimeMs = timeMs;
}

void App::Cleanup()
{
    m_pEngine->GetRenderBackendRef().Cleanup();
}
