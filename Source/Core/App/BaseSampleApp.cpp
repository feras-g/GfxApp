#include <Core/App/BaseSampleApp.h>
#include <Core/UIManager.h>

#include <stdio.h>

bool BaseSampleApp::Init(const char* appName)
{
	if (App::Init(appName))
	{
		m_UserCamera = Camera(60.0f, m_pEngine->GetWindowRef().getAspectRatio(), 0.1f, 100.0f);
		m_EditorCamera = Camera(60.0f, m_pEngine->GetWindowRef().getAspectRatio(), 0.1f, 100.0f);
		m_pRenderBackend = &m_pEngine->GetRenderBackendRef();

		m_CommonRenderResources.initWithDefaultConfig(*m_pRenderBackend);
		m_CommonRenderResources.pActiveCamera = &m_UserCamera;

		UIManager::Init(m_pEngine->GetWindowRef().getHandle(), *m_pRenderBackend);

		SampleInit();

		return true;
	}

	return false;
}

void BaseSampleApp::Update(float deltaTimeMs, float timeMs)
{
	App::Update(deltaTimeMs, timeMs);
	m_CommonRenderResources.pActiveCamera->GetCurrentCameraController().Update(deltaTimeMs);
	m_CommonRenderResources.UpdateFrameData(deltaTimeMs);
	UIManager::BeginNewFrame();
	SampleUpdate(deltaTimeMs, timeMs);
}

void BaseSampleApp::Render()
{
	SampleRender();
}

void BaseSampleApp::OnWindowSizeChanged(uint32_t width, uint32_t height)
{
	App::OnWindowSizeChanged(width, height);
	float aspectRatio = m_pEngine->GetWindowRef().getAspectRatio();
	m_UserCamera.SetAspectRatio(aspectRatio);
	m_EditorCamera.SetAspectRatio(aspectRatio);
	UI::viewportSize = { width, height };
}

void BaseSampleApp::OnMouseMove(uint32_t x, uint32_t y)
{
	if (not UIManager::WantCapture())
	{
		InputManager& input = InputManager::Get();

		if (input.IsLeftMouseButtonDown())
		{
			m_CommonRenderResources.pActiveCamera->Rotate({ x, y }, m_DeltaTimeMs);
		}
	}
}

void BaseSampleApp::OnLeftMouseButtonDown(uint32_t x, uint32_t y)
{
	UNUSED_PARAMETER(x);
	UNUSED_PARAMETER(y);

	if (not UIManager::WantCapture())
	{
		m_CommonRenderResources.pActiveCamera->SetBeginRotation(true);
	}
}

void BaseSampleApp::OnMiddleMouseButtonDown(uint32_t x, uint32_t y)
{
	UNUSED_PARAMETER(x);
	UNUSED_PARAMETER(y);
}

void BaseSampleApp::OnRightMouseButtonDown(uint32_t x, uint32_t y)
{
	UNUSED_PARAMETER(x);
	UNUSED_PARAMETER(y);
}

void BaseSampleApp::OnMouseWheel(int zDelta)
{
	UNUSED_PARAMETER(zDelta);
}

void BaseSampleApp::Cleanup()
{
	m_pRenderBackend->WaitIdleGPU();
	SampleCleanup();
	UIManager::Cleanup();
	App::Cleanup();
}