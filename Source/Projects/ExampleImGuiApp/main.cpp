#include <Core/App/BaseSampleApp.h>
#include <Core/UIManager.h>

class ExampleImGuiApp : public BaseSampleApp
{
public:
	void SampleInit() final override;
	void SampleUpdate(float deltaTimeMs, float timeMs) final override;
	void SampleRender() final override;
	void SampleCleanup() final override;
};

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

int main()
{
	ExampleImGuiApp app;
	app.Init("ExampleImGuiApp");
	app.Run();
}
