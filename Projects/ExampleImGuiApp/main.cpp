#include "App/BaseSampleApp.hpp"
#include "UI/UIManager.hpp"

class ExampleImGuiApp : public BaseSampleApp
{
public:
	void SampleInit() final override;
	void SampleUpdate(float deltaTimeMs, float timeMs) final override;
	void SampleRender() final override;
	void SampleCleanup() final override;

	virtual void SampleOnWindowResize(uint32_t width, uint32_t height) final override;
	virtual void SampleOnLeftMouseButtonDown(uint32_t x, uint32_t y) final override;
	virtual void SampleOnMiddleMouseButtonDown(uint32_t x, uint32_t y) final override;
	virtual void SampleOnRightMouseButtonDown(uint32_t x, uint32_t y) final override;
	virtual void SampleOnMouseMove(uint32_t x, uint32_t y) final override;
	virtual void SampleOnMouseWheel(int zDelta) final override;
};

int main()
{
	ExampleImGuiApp app;
	app.Init("ExampleImGuiApp");
	app.Run();
}

void ExampleImGuiApp::SampleInit()
{
	LOG_INFO("Initialized ExampleImGuiApp");
}

void ExampleImGuiApp::SampleUpdate(float deltaTimeMs, float timeMs)
{
}

void ExampleImGuiApp::SampleRender()
{
	RenderBackend& renderBackend = m_pEngine->GetRenderBackendRef();
	CommandBuffer cmdBuffer = renderBackend.BeginFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
	renderBackend.BeginRenderPassSwapchain();
	UIManager::Render(cmdBuffer);
	renderBackend.endRenderPass();
	renderBackend.submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void ExampleImGuiApp::SampleCleanup()
{
}

void ExampleImGuiApp::SampleOnWindowResize(uint32_t width, uint32_t height)
{
	UNUSED_PARAMETER(width);
	UNUSED_PARAMETER(height);
}

void ExampleImGuiApp::SampleOnLeftMouseButtonDown(uint32_t x, uint32_t y)
{
	UNUSED_PARAMETER(x);
	UNUSED_PARAMETER(y);
}

void ExampleImGuiApp::SampleOnMiddleMouseButtonDown(uint32_t x, uint32_t y)
{
	UNUSED_PARAMETER(x);
	UNUSED_PARAMETER(y);
}

void ExampleImGuiApp::SampleOnRightMouseButtonDown(uint32_t x, uint32_t y)
{
	UNUSED_PARAMETER(x);
	UNUSED_PARAMETER(y);
}

void ExampleImGuiApp::SampleOnMouseMove(uint32_t x, uint32_t y)
{
	UNUSED_PARAMETER(x);
	UNUSED_PARAMETER(y);
}

void ExampleImGuiApp::SampleOnMouseWheel(int zDelta)
{
	UNUSED_PARAMETER(zDelta);
}