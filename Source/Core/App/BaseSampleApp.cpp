#include <Core/App/BaseSampleApp.h>

#include <stdio.h>

void BaseSampleApp::init(const char* appName)
{
	if (App::init(appName))
	{
		m_UserCamera.init(60.0f, pWindow->getAspectRatio(), 0.1f, 100.0f);
		m_EditorCamera.init(60.0f, pWindow->getAspectRatio(), 0.1f, 100.0f);
		m_pCurrentCamera = &m_UserCamera;
		createFrameData();
		sampleInit();
	}
}

void BaseSampleApp::update(float dt)
{
	updateFrameData();
}

void BaseSampleApp::onWindowSizeChanged(uint32_t width, uint32_t height)
{
	App::onWindowSizeChanged(width, height);
}

void BaseSampleApp::onMouseMove(uint32_t x, uint32_t y)
{
	InputManager& input = InputManager::getInstance();

	if (m_CanMoveCamera)
	{
		if (InputManager::getInstance().mouse.isLeftButtonDown())
		{
			/* Do nothing for now .. */
		}
		if (input.mouse.isMiddleButtonDown())
		{
			if (input.isKeyDown(EngineKey::EngineKey_ModShift))
			{
				m_pCurrentCamera->pan({ x, y });
			}
			else
			{
				m_pCurrentCamera->rotate({ x, y });
			}
		}

		if (input.mouse.isRightButtonDown())
		{
			m_pCurrentCamera->zoom({ x, y });
		}
	}
}

void BaseSampleApp::onLeftMouseButtonDown(uint32_t x, uint32_t y)
{
	m_pCurrentCamera->setIsFirstMouseLeftClick(true);
}

void BaseSampleApp::onMiddleMouseButtonDown(uint32_t x, uint32_t y)
{
	m_pCurrentCamera->setIsFirstMouseMiddleClick(true);
}

void BaseSampleApp::onRightMouseButtonDown(uint32_t x, uint32_t y)
{
	m_pCurrentCamera->setIsFirstMouseRightClick(true);
}

void BaseSampleApp::onMouseWheel(int zDelta)
{
}

void BaseSampleApp::createFrameData()
{
	for (size_t frameIdx = 0; frameIdx < m_FrameData.size(); frameIdx++)
	{
		m_FrameData[frameIdx].GPUData.uniformBuffer.desc.usageFlags = BufferDesc::UNIFORM_BUFFER;
		m_FrameData[frameIdx].GPUData.uniformBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
		m_FrameData[frameIdx].GPUData.uniformBuffer.desc.sizeBytes = sizeof(FrameData::CPUData);
		pRenderBackend->createBuffer(m_FrameData[frameIdx].GPUData.uniformBuffer, &m_FrameData[frameIdx].CPUData, sizeof(FrameData::CPUData));
	}
}

void BaseSampleApp::updateFrameData()
{
	const int frameIdx = pRenderBackend->getCurrentFrameIndex();
	m_FrameData[frameIdx].CPUData.viewProjection = m_pCurrentCamera->getProjection() * m_pCurrentCamera->getView();
	m_FrameData[frameIdx].CPUData.viewInv = glm::inverse(m_pCurrentCamera->getView());
	m_FrameData[frameIdx].CPUData.projectionInv = glm::inverse(m_pCurrentCamera->getProjection());
	m_FrameData[frameIdx].CPUData.dt = Timer::getTime();
	memcpy(m_FrameData[frameIdx].GPUData.uniformBuffer.mapPtr, &m_FrameData[frameIdx].CPUData, sizeof(m_FrameData[frameIdx].CPUData));
}