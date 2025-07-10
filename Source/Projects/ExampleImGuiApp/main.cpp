#include <Core/App/BaseSampleApp.h>
#include <Core/UIManager.h>

class ExampleImGuiApp : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void Update(float deltaTimeMs, float timeMs) override;
	void render() override;
	void cleanup() override;
};

void ExampleImGuiApp::sampleInit()
{
	LOG_INFO("Initialized ExampleImGuiApp");
}

void ExampleImGuiApp::Update(float deltaTimeMs, float timeMs)
{
	BaseSampleApp::Update(deltaTimeMs, timeMs);
}

void ExampleImGuiApp::render()
{
	RenderBackend& renderBackend = m_pEngine->GetRenderBackendRef();
	CommandBuffer cmdBuffer = renderBackend.BeginFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
	renderBackend.beginRenderPassSwapchain();
	UIManager::Render(cmdBuffer);
	renderBackend.endRenderPass();
	renderBackend.submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void ExampleImGuiApp::cleanup()
{
	m_pRenderBackend->WaitIdleGPU();
	BaseSampleApp::Cleanup();
}

int main()
{
	ExampleImGuiApp app;
	app.Init("ExampleImGuiApp");
	app.runMainLoop();
}
