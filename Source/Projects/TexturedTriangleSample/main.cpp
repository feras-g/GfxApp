#include <Core/App/BaseSampleApp.h>
 
class TexturedTriangleSample : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void update(float dt) override;
	void render() override;
protected:
	
};

void TexturedTriangleSample::sampleInit()
{
	printf("Initializing TexturedTriangleSample\n");
}

void TexturedTriangleSample::update(float dt)
{
	BaseSampleApp::update(dt);
}

void TexturedTriangleSample::render()
{
	CommandBuffer cmdBuffer = renderBackend->beginCommandBuffer(QueueFamily::GRAPHICS);
	renderBackend->beginRenderPassSwapchain();
	renderBackend->endRenderPass();
	renderBackend->submitCommandBuffer(QueueFamily::GRAPHICS);
}

int main()
{
	TexturedTriangleSample app;
	app.init("TexturedTriangleSample");
	app.runMainLoop();
}
