#include <Core/App/BaseSampleApp.h>
#include <Core/UIManager.h>

class DefaultSample : public BaseSampleApp
{
public:
	void SampleInit() final override;
	void Update(float deltaTimeMs, float timeMs) override;
	void Render() override;
	void OnWindowSizeChanged(uint32_t width, uint32_t height) override;
	void OnMouseMove(uint32_t x, uint32_t y) override;
	void OnLeftMouseButtonDown(uint32_t x, uint32_t y) override;
	void Cleanup() override;
};

void DefaultSample::SampleInit()
{
	printf("Initializing DefaultSample\n");
}

void DefaultSample::Update(float deltaTimeMs, float timeMs)
{
	BaseSampleApp::Update(deltaTimeMs, timeMs);
	static Sampler clampLinearSampler = m_pEngine->GetRenderBackendRef().GetOrCreateSampler(SamplerType::CLAMP_LINEAR);
	m_CommonRenderResources.updateFrameData(deltaTimeMs);
}

void DefaultSample::Render()
{
	RenderBackend& renderBackend = *m_pRenderBackend;
	static const ViewportDesc viewportDesc { .width = static_cast<float>(renderBackend.swapchain->desc.width), .height = static_cast<float>(renderBackend.swapchain->desc.height) };
	static const Rect scissorDesc { .width = renderBackend.swapchain->desc.width, .height = renderBackend.swapchain->desc.height };
	CommandBuffer cmdBuffer = renderBackend.BeginFrameCommandBuffer(QueueFamily::QF_GRAPHICS);

	Texture& currentColorAttachment = m_CommonRenderResources.offscreenColorAttachment[m_pEngine->GetRenderBackendRef().GetCurrentFrameIndex()].texture;
	renderBackend.addImageMemoryBarrier(cmdBuffer, currentColorAttachment, ImageLayout::COLOR_ATTACHMENT);
	/* render stuff */
	renderBackend.addImageMemoryBarrier(cmdBuffer, currentColorAttachment, ImageLayout::SHADER_READ_ONLY);

	renderBackend.beginRenderPassSwapchain();
	renderBackend.SetViewports(1, &viewportDesc);
	renderBackend.SetScissors(1, &scissorDesc);
	UIManager::Render(cmdBuffer);
	renderBackend.endRenderPass();
	renderBackend.submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void DefaultSample::OnWindowSizeChanged(uint32_t width, uint32_t height)
{
	BaseSampleApp::OnWindowSizeChanged(width, height);
}

void DefaultSample::OnMouseMove(uint32_t x, uint32_t y)
{
	BaseSampleApp::OnMouseMove(x, y);
}

void DefaultSample::OnLeftMouseButtonDown(uint32_t x, uint32_t y)
{
	BaseSampleApp::OnLeftMouseButtonDown(x, y);
}

void DefaultSample::Cleanup()
{
	UIManager::Cleanup();
}

int main()
{
	DefaultSample app;
	app.Init("DefaultSample");
	app.runMainLoop();
}
