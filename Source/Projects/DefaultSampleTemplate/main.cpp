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
	EngineImGui::init(m_pEngine->getWindowRef().getHandle(), m_pEngine->getRenderBackendRef());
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
	RenderBackend& renderBackend = m_pEngine->getRenderBackendRef();
	const ViewportDesc viewportDesc{ .width = static_cast<float>(renderBackend.swapchain->desc.width), .height = static_cast<float>(renderBackend.swapchain->desc.height) };
	const Rect scissorDesc{ .width = renderBackend.swapchain->desc.width, .height = renderBackend.swapchain->desc.height };

	CommandBuffer cmdBuffer = renderBackend.beginFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
	renderBackend.beginRenderPassSwapchain();
	renderBackend.setViewports(1, &viewportDesc);
	renderBackend.setScissors(1, &scissorDesc);
	EngineImGui::render(cmdBuffer);
	renderBackend.endRenderPass();
	renderBackend.submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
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
