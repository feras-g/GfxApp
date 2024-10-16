#include <Core/App/BaseSampleApp.h>

#include <stdio.h>

void BaseSampleApp::init(const char* appName)
{
	if (App::init(appName))
	{
		m_Camera.init(60.0f, window->getAspectRatio(), 0.1f, 100.0f);
		m_Camera.createGPUBuffer(App::renderBackend.get());
		sampleInit();
	}
}

void BaseSampleApp::update(float dt)
{
	m_Camera.update(dt);
	//printf("Updating BaseSampleApp\n");
}

void BaseSampleApp::onWindowSizeChanged(uint32_t width, uint32_t height)
{
	App::onWindowSizeChanged(width, height);
	m_Camera.setAspectRatio(window->getAspectRatio());
}

void BaseSampleApp::onMouseMove(uint32_t x, uint32_t y)
{
	if (InputManager::getInstance().mouse.isLeftButtonDown())
	{
		m_Camera.rotate({ x, y });
	}
}

void BaseSampleApp::onLeftMouseButtonDown(uint32_t x, uint32_t y)
{
	m_Camera.setIsFirstMouseClick(true);
}