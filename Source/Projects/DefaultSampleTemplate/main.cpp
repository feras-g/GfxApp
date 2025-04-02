#include <Core/App/BaseSampleApp.h>
#include <Core/EngineImGui.h>

class DefaultSample : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void update(float deltaTimeMs, float timeMs) override;
	void render() override;
	void onWindowSizeChanged(uint32_t width, uint32_t height) override;
	void onMouseMove(uint32_t x, uint32_t y) override;
	void onLeftMouseButtonDown(uint32_t x, uint32_t y) override;
	void cleanup() override;
};

void DefaultSample::sampleInit()
{
	EngineImGui::init(m_pEngine->getWindowRef().getHandle(), *m_pRenderBackend);
	printf("Initializing DefaultSample\n");
}

void DefaultSample::update(float deltaTimeMs, float timeMs)
{
	BaseSampleApp::update(deltaTimeMs, timeMs);

	EngineImGui::beginFrame();
	static Sampler clampLinearSampler = m_pEngine->getRenderBackendRef().GetSampler(SamplerType::CLAMP_LINEAR);
	UI::renderSceneViewport(*m_CommonRenderResources.pActiveCamera, m_CommonRenderResources.offscreenColorAttachment[m_pEngine->getRenderBackendRef().getCurrentFrameIndex()].texture, clampLinearSampler);
	m_CanUpdateCamera = UI::isViewportHovered || (m_CommonRenderResources.pActiveCamera == &m_EditorCamera);
	m_CommonRenderResources.updateFrameData(m_CanUpdateCamera, deltaTimeMs);
}

void DefaultSample::render()
{
	RenderBackend& renderBackend = *m_pRenderBackend;
	static const ViewportDesc viewportDesc { .width = static_cast<float>(renderBackend.swapchain->desc.width), .height = static_cast<float>(renderBackend.swapchain->desc.height) };
	static const Rect scissorDesc { .width = renderBackend.swapchain->desc.width, .height = renderBackend.swapchain->desc.height };
	CommandBuffer cmdBuffer = renderBackend.beginFrameCommandBuffer(QueueFamily::QF_GRAPHICS);

	Texture& currentColorAttachment = m_CommonRenderResources.offscreenColorAttachment[m_pEngine->getRenderBackendRef().getCurrentFrameIndex()].texture;
	renderBackend.addImageMemoryBarrier(cmdBuffer, currentColorAttachment, ImageLayout::COLOR_ATTACHMENT);
	/* render stuff */
	renderBackend.addImageMemoryBarrier(cmdBuffer, currentColorAttachment, ImageLayout::SHADER_READ_ONLY);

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
