#include <Engine/Core/BaseSampleApp.h>
#include <Engine/Core/EngineImGui.h>
#include <Engine/Util/Logger.h>

#include <Windows.h>
#include <stdio.h>
 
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
	EngineImGui::init(App::window->getHandle(), App::graphicsBackend.get());
	LOG_INFO("Initialized ExampleImGuiApp");
}

void ExampleImGuiApp::update(float dt)
{
	EngineImGui::update(dt);
	//printf("Updating ExampleImGuiApp\n");
}

void ExampleImGuiApp::render()
{
	CommandBuffer cmdBuffer = graphicsBackend->beginCommandBuffer(QueueFamily::GRAPHICS);
	graphicsBackend->beginRenderPassSwapchain();
	EngineImGui::render(cmdBuffer);
	graphicsBackend->endRenderPass();
	graphicsBackend->submitCommandBuffer(QueueFamily::GRAPHICS);
}

void ExampleImGuiApp::cleanup()
{
	graphicsBackend->waitForIdleGPU();
	EngineImGui::cleanup();
	App::cleanup();
}

int main()
{
	ExampleImGuiApp app;
	app.init("ExampleImGuiApp");
	app.runMainLoop();
}
