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
	EngineImGui::init(m_pEngine->getWindowRef().getHandle(), *m_pRenderBackend);
	LOG_INFO("Initialized ExampleImGuiApp");
}

void ExampleImGuiApp::update(float deltaTimeMs, float timeMs)
{
	EngineImGui::beginFrame();
}

void ExampleImGuiApp::render()
{
	RenderBackend& renderBackend = m_pEngine->getRenderBackendRef();
	CommandBuffer cmdBuffer = renderBackend.beginFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
	renderBackend.beginRenderPassSwapchain();
	EngineImGui::render(cmdBuffer);
	renderBackend.endRenderPass();
	renderBackend.submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void ExampleImGuiApp::cleanup()
{
	m_pRenderBackend->waitIdleGPU();
	EngineImGui::cleanup();
	App::cleanup();
}

int main()
{
	ExampleImGuiApp app;
	app.init("ExampleImGuiApp");
	app.runMainLoop();
}
