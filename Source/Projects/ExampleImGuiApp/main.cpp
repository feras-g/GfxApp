#include <Core/App/BaseSampleApp.h>
#include <Core/EngineImGui.h>

class ExampleImGuiApp : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void update(float deltaTimeMs, float timeMs) override;
	void render() override;
	void cleanup() override;
};

void ExampleImGuiApp::sampleInit()
{
	LOG_INFO("Initialized ExampleImGuiApp");
}

void ExampleImGuiApp::update(float deltaTimeMs, float timeMs)
{
	BaseSampleApp::update(deltaTimeMs, timeMs);
}

void ExampleImGuiApp::render()
{
	RenderBackend& renderBackend = m_pEngine->getRenderBackendRef();
	CommandBuffer cmdBuffer = renderBackend.beginFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
	renderBackend.beginRenderPassSwapchain();
	UIManager::render(cmdBuffer);
	renderBackend.endRenderPass();
	renderBackend.submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void ExampleImGuiApp::cleanup()
{
	m_pRenderBackend->waitIdleGPU();
	BaseSampleApp::cleanup();
}

int main()
{
	ExampleImGuiApp app;
	app.init("ExampleImGuiApp");
	app.runMainLoop();
}
