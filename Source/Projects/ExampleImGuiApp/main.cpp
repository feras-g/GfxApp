#include <Engine/Core/BaseSampleApp.h>
#include <Engine/Core/EngineImGui.h>
#include <Engine/Graphics/Components/RenderBackend.h>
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
	CommandBuffer cmdBuffer = renderBackend->beginCommandBuffer(QueueFamily::GRAPHICS);
	renderBackend->beginRenderPassSwapchain();
	EngineImGui::render(cmdBuffer);
	renderBackend->endRenderPass();
	renderBackend->submitCommandBuffer(QueueFamily::GRAPHICS);
}

void ExampleImGuiApp::cleanup()
{
	renderBackend->waitForIdleGPU();
	EngineImGui::cleanup();
	App::cleanup();
}

int main()
{
	ExampleImGuiApp app;
	app.init("ExampleImGuiApp");
	app.runMainLoop();
}
