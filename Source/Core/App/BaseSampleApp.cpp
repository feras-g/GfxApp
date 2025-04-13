#include <Core/App/BaseSampleApp.h>
#include <Core/EngineImGui.h>

#include <stdio.h>

void BaseSampleApp::init(const char* appName)
{
	if (App::init(appName))
	{
		m_UserCamera.init(60.0f, m_pEngine->getWindowRef().getAspectRatio(), 0.1f, 100.0f);
		m_EditorCamera.init(60.0f, m_pEngine->getWindowRef().getAspectRatio(), 0.1f, 100.0f);
		m_pRenderBackend = &m_pEngine->getRenderBackendRef();

		m_CommonRenderResources.initWithDefaultConfig(*m_pRenderBackend);
		m_CommonRenderResources.pActiveCamera = &m_UserCamera;

		UIManager::init(m_pEngine->getWindowRef().getHandle(), *m_pRenderBackend);

		sampleInit();
	}
}

void BaseSampleApp::update(float deltaTimeMs, float timeMs)
{
	UIManager::beginNewFrame();
}

void BaseSampleApp::onWindowSizeChanged(uint32_t width, uint32_t height)
{
	App::onWindowSizeChanged(width, height);
}

void BaseSampleApp::onMouseMove(uint32_t x, uint32_t y)
{
	InputManager& input = InputManager::Get();

	if (m_CanUpdateCamera)
	{
		if (input.IsLeftMouseButtonDown())
		{
			m_CommonRenderResources.pActiveCamera->rotate({ x, y });
		}
		if (input.IsMiddleMouseButtonDown())
		{
			m_CommonRenderResources.pActiveCamera->pan({ x, y });
		}

		if (input.IsRightMouseButtonDown())
		{
			m_CommonRenderResources.pActiveCamera->zoom({ x, y });
		}
	}
}

void BaseSampleApp::onLeftMouseButtonDown(uint32_t x, uint32_t y)
{
	m_CommonRenderResources.pActiveCamera->setBeginRotation(true);
}

void BaseSampleApp::onMiddleMouseButtonDown(uint32_t x, uint32_t y)
{
	m_CommonRenderResources.pActiveCamera->setBeginPan(true);
}

void BaseSampleApp::onRightMouseButtonDown(uint32_t x, uint32_t y)
{
	m_CommonRenderResources.pActiveCamera->setBeginZoom(true);
}

void BaseSampleApp::onMouseWheel(int zDelta)
{

}

void BaseSampleApp::uiCameraEditor()
{
	if (UIManager::beginWindow("Camera Controls"))
	{
		if (UIManager::button("Viewport Top View"))
		{
			m_EditorCamera.controller.setRadius(15);
			m_EditorCamera.controller.setPolarAngle(glm::radians(90.0f));
			m_EditorCamera.controller.setAzimuthAngle(glm::radians(0.0f));
			m_CommonRenderResources.pActiveCamera = &m_EditorCamera;
		}
		if (UIManager::button("Viewport Bottom View"))
		{
			m_EditorCamera.controller.setRadius(15);
			m_EditorCamera.controller.setPolarAngle(glm::radians(-90.0f));
			m_EditorCamera.controller.setAzimuthAngle(glm::radians(0.0f));
			m_CommonRenderResources.pActiveCamera = &m_EditorCamera;
		}

		if (UIManager::button("Viewport Left View"))
		{
			m_EditorCamera.controller.setRadius(15);
			m_EditorCamera.controller.setPolarAngle(glm::radians(0.0f));
			m_EditorCamera.controller.setAzimuthAngle(glm::radians(-180.0f));
			m_CommonRenderResources.pActiveCamera = &m_EditorCamera;
		}

		if (UIManager::button("Viewport Right View"))
		{
			m_EditorCamera.controller.setRadius(15);
			m_EditorCamera.controller.setPolarAngle(glm::radians(0.0f));
			m_EditorCamera.controller.setAzimuthAngle(glm::radians(180.0f));
			m_CommonRenderResources.pActiveCamera = &m_EditorCamera;
		}

		if (UIManager::button("Player Camera"))
		{
			m_CommonRenderResources.pActiveCamera = &m_UserCamera;
		}
	}

	m_CommonRenderResources.pActiveCamera->uiEditorMenu();

	UIManager::endWindow();
}

void BaseSampleApp::cleanup()
{
	UIManager::cleanup();
	App::cleanup();
}