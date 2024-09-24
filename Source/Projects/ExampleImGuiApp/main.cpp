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
	EngineImGui::init(App::window->getHandle(), App::renderBackend.get());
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
	renderBackend->beginFrameCommandBuffer(cmdBuffer, QueueFamily::QF_GRAPHICS);
	renderBackend->beginRenderPassSwapchain();
	EngineImGui::render(cmdBuffer);
	renderBackend->endRenderPass();
	renderBackend->submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void ExampleImGuiApp::cleanup()
{
	renderBackend->waitIdleGPU();
	EngineImGui::cleanup();
	App::cleanup();
}

int main()
{
	ExampleImGuiApp app;
	app.init("ExampleImGuiApp");
	app.runMainLoop();
}
