#include "App/BaseSampleApp.hpp"
#include "UI/UIManager.hpp"

class DefaultSample : public BaseSampleApp
{
public:
	virtual void SampleInit() final override;
	virtual void SampleUpdate(float deltaTimeMs, float timeMs) final override;
	virtual void SampleRender() final override;
	virtual void SampleCleanup() final override;

	virtual void SampleOnWindowResize(uint32_t width, uint32_t height) final override;
	virtual void SampleOnLeftMouseButtonDown(uint32_t x, uint32_t y) final override;
	virtual void SampleOnMiddleMouseButtonDown(uint32_t x, uint32_t y) final override;
	virtual void SampleOnRightMouseButtonDown(uint32_t x, uint32_t y) final override;
	virtual void SampleOnMouseMove(uint32_t x, uint32_t y) final override;
	virtual void SampleOnMouseWheel(int zDelta) final override;
};

int main()
{
	DefaultSample sample;
	sample.Init("DefaultSample");
	sample.Run();
}

void DefaultSample::SampleInit()
{
	LOG_INFO("Initializing DefaultSample\n");
}

void DefaultSample::SampleUpdate(float deltaTimeMs, float timeMs)
{
	Frame& currentFrame = m_Frames[m_pRenderBackend->GetCurrentFrameIndex()];
	static Sampler clampLinearSampler = m_pEngine->GetRenderBackendRef().GetOrCreateSampler(SamplerType::CLAMP_LINEAR);
	currentFrame.UpdateData(*m_pActiveCamera, deltaTimeMs);
}

void DefaultSample::SampleRender()
{
	Frame& currentFrame = m_Frames[m_pRenderBackend->GetCurrentFrameIndex()];

	RenderBackend& renderBackend = *m_pRenderBackend;
	static const ViewportDesc viewportDesc { .width = static_cast<float>(renderBackend.swapchain->desc.width), .height = static_cast<float>(renderBackend.swapchain->desc.height) };
	static const Rect scissorDesc { .width = renderBackend.swapchain->desc.width, .height = renderBackend.swapchain->desc.height };
	CommandBuffer cmdBuffer = renderBackend.BeginFrameCommandBuffer(QueueFamily::QF_GRAPHICS);

	Texture& currentColorAttachment = currentFrame.attachments.color.texture;
	renderBackend.AddImageMemoryBarrier(cmdBuffer, currentColorAttachment, ImageLayout::COLOR_ATTACHMENT);
	/* render something */
	renderBackend.AddImageMemoryBarrier(cmdBuffer, currentColorAttachment, ImageLayout::SHADER_READ_ONLY);

	renderBackend.BeginRenderPassSwapchain();
	renderBackend.SetViewports(1, &viewportDesc);
	renderBackend.SetScissors(1, &scissorDesc);
	UIManager::Render(cmdBuffer);
	renderBackend.endRenderPass();
	renderBackend.submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void DefaultSample::SampleCleanup()
{
}

void DefaultSample::SampleOnWindowResize(uint32_t width, uint32_t height)
{
	UNUSED_PARAMETER(width);
	UNUSED_PARAMETER(height);
}

void DefaultSample::SampleOnLeftMouseButtonDown(uint32_t x, uint32_t y)
{
	UNUSED_PARAMETER(x);
	UNUSED_PARAMETER(y);
}

void DefaultSample::SampleOnMiddleMouseButtonDown(uint32_t x, uint32_t y)
{
	UNUSED_PARAMETER(x);
	UNUSED_PARAMETER(y);
}

void DefaultSample::SampleOnRightMouseButtonDown(uint32_t x, uint32_t y)
{
	UNUSED_PARAMETER(x);
	UNUSED_PARAMETER(y);
}

void DefaultSample::SampleOnMouseMove(uint32_t x, uint32_t y)
{
	UNUSED_PARAMETER(x);
	UNUSED_PARAMETER(y);
}

void DefaultSample::SampleOnMouseWheel(int zDelta)
{
	UNUSED_PARAMETER(zDelta);
}
