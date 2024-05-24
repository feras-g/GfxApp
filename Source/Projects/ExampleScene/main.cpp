#include <Engine/Core/BaseSampleApp.h>
#include <Windows.h>
#include <stdio.h>
 
class ExampleSceneApp : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void update(float dt) override;
	void render() override;
};

void ExampleSceneApp::sampleInit()
{
	printf("Initializing ExampleSceneApp\n");
}

void ExampleSceneApp::update(float dt)
{
	BaseSampleApp::update(dt);
	//printf("Updating ExampleSceneApp\n");
}

void ExampleSceneApp::render()
{
	CommandBuffer cmdBuffer = graphicsBackend->beginCommandBuffer(QueueFamily::GRAPHICS);
	graphicsBackend->acquireNextSwapchainImage();
	graphicsBackend->submitCommandBuffer(QueueFamily::GRAPHICS);
	graphicsBackend->presentSwapchainImage();
}

int main()
{
	ExampleSceneApp app;
	app.init("ExampleSceneApp");
	app.run_main_loop();
}
