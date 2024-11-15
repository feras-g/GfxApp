#include <Core/App/BaseSampleApp.h>
#include <Core/EngineImGui.h>

class DefaultSample : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void update(float dt) override;
	void render() override;
	void onWindowSizeChanged(uint32_t width, uint32_t height) override;
	void onMouseMove(uint32_t x, uint32_t y) override;
	void onLeftMouseButtonDown(uint32_t x, uint32_t y) override;

	void cleanup() override;

protected:
};

void DefaultSample::sampleInit()
{
	EngineImGui::init(App::pWindow->getHandle(), App::pRenderBackend.get());
	printf("Initializing DefaultSample\n");
}

void DefaultSample::update(float dt)
{
	EngineImGui::update(dt);
	BaseSampleApp::update(dt);
	InputManager& input = InputManager::getInstance();
}

void DefaultSample::render()
{
	const ViewportDesc viewportDesc{ .width = static_cast<float>(pRenderBackend->getSwapchainWidth()), .height = static_cast<float>(pRenderBackend->getSwapchainHeight()) };
	const Rect scissorDesc{ .width = pRenderBackend->getSwapchainWidth(), .height = pRenderBackend->getSwapchainHeight() };

	CommandBuffer cmdBuffer;
	pRenderBackend->beginFrameCommandBuffer(cmdBuffer, QueueFamily::QF_GRAPHICS);
	pRenderBackend->beginRenderPassSwapchain();
	pRenderBackend->setViewports(1, &viewportDesc);
	pRenderBackend->setScissors(1, &scissorDesc);
	EngineImGui::render(cmdBuffer);
	pRenderBackend->endRenderPass();
	pRenderBackend->submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void DefaultSample::onWindowSizeChanged(uint32_t width, uint32_t height)
{
	BaseSampleApp::onWindowSizeChanged(width, height);
}

void DefaultSample::onMouseMove(uint32_t x, uint32_t y)
{
	BaseSampleApp::onMouseMove(x, y);
}

void DefaultSample::onLeftMouseButtonDown(uint32_t x, uint32_t y)
{
	BaseSampleApp::onLeftMouseButtonDown(x, y);
}

void DefaultSample::cleanup()
{
	EngineImGui::cleanup();
}

int main()
{
	DefaultSample app;
	app.init("DefaultSample");
	app.runMainLoop();
}
