#include "App/BaseSampleApp.hpp"
#include "UI/UIManager.hpp"
#include "Window/Input.hpp"

#include <stdio.h>

bool BaseSampleApp::Init(const char* appName)
{
	if (App::Init(appName))
	{
		m_UserCamera = Camera(60.0f, m_pEngine->GetWindowRef().getAspectRatio(), 0.1f, 100.0f);
		m_EditorCamera = Camera(60.0f, m_pEngine->GetWindowRef().getAspectRatio(), 0.1f, 100.0f);
		m_pRenderBackend = &m_pEngine->GetRenderBackendRef();

		for (Frame& frame : m_Frames)
		{
			frame.Init(*m_pRenderBackend);
		}

		m_pActiveCamera = &m_UserCamera;

		UIManager::Init(m_pEngine->GetWindowRef().getHandle(), *m_pRenderBackend);

		SampleInit();

		return true;
	}

	return false;
}

void BaseSampleApp::Update(float deltaTimeMs, float timeMs)
{
	App::Update(deltaTimeMs, timeMs);
	m_pActiveCamera->Update(deltaTimeMs);
	m_Frames[m_pRenderBackend->GetCurrentFrameIndex()].UpdateData(*m_pActiveCamera, deltaTimeMs);
	UIManager::BeginNewFrame();
	SampleUpdate(deltaTimeMs, timeMs);
}

void BaseSampleApp::Render()
{
	SampleRender();
}

void BaseSampleApp::OnWindowResize(uint32_t width, uint32_t height)
{
	App::OnWindowResize(width, height);
	float aspectRatio = m_pEngine->GetWindowRef().getAspectRatio();
	m_UserCamera.SetAspectRatio(aspectRatio);
	m_EditorCamera.SetAspectRatio(aspectRatio);
	UI::viewportSize = { width, height };

	SampleOnWindowResize(width, height);
}

void BaseSampleApp::OnMouseMove(uint32_t x, uint32_t y)
{
	if (not UIManager::WantCapture())
	{
		InputManager& input = InputManager::Get();

		if (input.IsLeftMouseButtonDown())
		{
			m_pActiveCamera->Rotate({ x, y }, m_DeltaTimeMs);
		}
	}

	SampleOnMouseMove(x, y);
}

void BaseSampleApp::OnLeftMouseButtonDown(uint32_t x, uint32_t y)
{
	if (not UIManager::WantCapture())
	{
		m_pActiveCamera->SetBeginRotation(true);
	}

	SampleOnLeftMouseButtonDown(x, y);
}

void BaseSampleApp::OnMiddleMouseButtonDown(uint32_t x, uint32_t y)
{
	SampleOnMiddleMouseButtonDown(x, y);
}

void BaseSampleApp::OnRightMouseButtonDown(uint32_t x, uint32_t y)
{
	SampleOnRightMouseButtonDown(x, y);
}

void BaseSampleApp::OnMouseWheel(int zDelta)
{
	SampleOnMouseWheel(zDelta);
}

void BaseSampleApp::Cleanup()
{
	m_pRenderBackend->WaitIdleGPU();
	SampleCleanup();
	UIManager::Cleanup();
	App::Cleanup();
}