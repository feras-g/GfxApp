#include <Core/App/BaseSampleApp.h>
 
class TexturedTriangleSample : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void update(float dt) override;
	void render() override;
protected:
	Texture m_checkerboardTexture;
};

void TexturedTriangleSample::sampleInit()
{
	printf("Initializing TexturedTriangleSample\n");

	std::array<uint8_t, 256 * 256> pixelData;

	for (int x = 0; x < 256; x++)
	{
		for (int y = 0; y < 256; y++)
		{
			if (x % 10 == 0)
			{
				pixelData[x * 256 + y] = 127;
			}
			else
			{
				pixelData[x * 256 + y] = 255;
			}
		}
	}

	m_checkerboardTexture.desc.width = 256;
	m_checkerboardTexture.desc.height = 256;
	m_checkerboardTexture.desc.format = Format::R8_UINT;
	m_checkerboardTexture.desc.arrayLayers = 1;
	m_checkerboardTexture.desc.imageUsage = TextureDesc::Usage::SAMPLED;
	m_checkerboardTexture.desc.imageAspect = ImageAspect::ASPECT_COLOR;
	renderBackend->createTexture(m_checkerboardTexture, pixelData.data(), pixelData.size());
}

void TexturedTriangleSample::update(float dt)
{
	BaseSampleApp::update(dt);
}

void TexturedTriangleSample::render()
{
	CommandBuffer cmdBuffer;
	renderBackend->beginFrameCommandBuffer(cmdBuffer, QueueFamily::GRAPHICS);
	renderBackend->beginRenderPassSwapchain();
	renderBackend->endRenderPass();
	renderBackend->submitFrameCommandBuffer(QueueFamily::GRAPHICS);
}

int main()
{
	TexturedTriangleSample app;
	app.init("TexturedTriangleSample");
	app.runMainLoop();
}
