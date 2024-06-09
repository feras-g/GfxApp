#include <Engine/Core/BaseImGuiApp.h>
#include <Windows.h>
#include <stdio.h>
 
class ExampleImGuiApp : public BaseImGuiApp
{
public:
	void sampleInit() final override;
	void update(float dt) override;
	void render() override;
};

void ExampleImGuiApp::sampleInit()
{
	printf("Initializing ExampleImGuiApp\n");
}

void ExampleImGuiApp::update(float dt)
{
	BaseImGuiApp::update(dt);
	//printf("Updating ExampleImGuiApp\n");
}

void ExampleImGuiApp::render()
{
	CommandBuffer cmdBuffer = graphicsBackend->beginCommandBuffer(QueueFamily::GRAPHICS);
	graphicsBackend->beginRenderPassSwapchain();
	BaseImGuiApp::renderImGui(cmdBuffer);
	graphicsBackend->endRenderPass();
	graphicsBackend->submitCommandBuffer(QueueFamily::GRAPHICS);
}

int main()
{
	ExampleImGuiApp app;
	app.init("ExampleImGuiApp");
	app.runMainLoop();
}
