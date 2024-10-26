#include <Core/App/BaseSampleApp.h>
#include <Core/EngineImGui.h>
 
class ExampleImGuiApp : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void update(float dt) override;
	void render() override;
	void cleanup() override;
};

void ExampleImGuiApp::sampleInit()
{
	EngineImGui::init(App::pWindow->getHandle(), App::pRenderBackend.get());
	LOG_INFO("Initialized ExampleImGuiApp");
}

void ExampleImGuiApp::update(float dt)
{
	EngineImGui::update(dt);
	//printf("Updating ExampleImGuiApp\n");
}

void ExampleImGuiApp::render()
{
	CommandBuffer cmdBuffer;
	pRenderBackend->beginFrameCommandBuffer(cmdBuffer, QueueFamily::QF_GRAPHICS);
	pRenderBackend->beginRenderPassSwapchain();
	EngineImGui::render(cmdBuffer);
	pRenderBackend->endRenderPass();
	pRenderBackend->submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void ExampleImGuiApp::cleanup()
{
	pRenderBackend->waitIdleGPU();
	EngineImGui::cleanup();
	App::cleanup();
}

int main()
{
	ExampleImGuiApp app;
	app.init("ExampleImGuiApp");
	app.runMainLoop();
}
