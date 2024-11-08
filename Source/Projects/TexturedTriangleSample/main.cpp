#include <Core/App/BaseSampleApp.h>
#include <Core/Util/Utils.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <Core/EngineImGui.h>

#include <Core/Graphics/Mesh.h>

class TexturedTriangleSample : public BaseSampleApp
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
	Shader m_VertexShader_Mesh;
	Shader m_FragmentShader_Textured;

	GraphicsPipeline m_TexturedMeshGraphicsPipeline;

	Image m_Image;
	Texture m_Texture;
	Material m_Material;

	Mesh m_TriangleMesh;
};

void TexturedTriangleSample::sampleInit()
{
	EngineImGui::init(App::pWindow->getHandle(), App::pRenderBackend.get());

	printf("Initializing TexturedTriangleSample\n");

	m_Image.loadFromFile(GenericUtils::getWorkingDirectoryPath() + "/Assets/Images/32x32.png");
	m_Texture.debugName = "Texture";
	m_Texture.desc.format = Format::R8G8B8A8_UNORM;
	m_Texture.desc.width = m_Image.width;
	m_Texture.desc.height = m_Image.height;
	m_Texture.desc.imageAspect = ImageAspect::ASPECT_COLOR;
	m_Texture.desc.imageUsage = ImageUsage::USAGE_SAMPLED;
	pRenderBackend->createTexture(m_Texture, m_Image.getDataPtr(), m_Image.getSizeBytes());

	std::array<Vertex_PosNormalTexCoord::Element, 3> triangleVertices
	{
		// UV space is (0,0) in top-left corner
		// NDC space origing is (-1, -1) in top-left corner. Y axis points down.
		Vertex_PosNormalTexCoord::Element{.position = { -1.0f,  1.0f, 0.0f, 1.0f }, .texcoord = { 0.0f,  1.0f }}, // bottom left
		Vertex_PosNormalTexCoord::Element{.position = {  1.0f,  1.0f, 0.0f, 1.0f }, .texcoord = { 1.0f,  1.0f }}, // bottom right
		Vertex_PosNormalTexCoord::Element{.position = {  0.0f, -1.0f, 0.0f, 1.0f }, .texcoord = { 0.5f,  0.0f }}, // up
	};

	m_TriangleMesh.createFromData(*pRenderBackend, triangleVertices);

	DescriptorSet perFrameDescriptorSet;
	perFrameDescriptorSet.layout.bindings.push_back(
		{
			.debugName = "Descriptor Binding : Camera UBO",
			.bindingNumber = 0,
			.descriptorCount = 1,
			.descriptorType = DescriptorType::UNIFORM_BUFFER,
			.shaderStages = ShaderStageFlag::SHADER_STAGE_VERTEX,
			.bufferDescriptorData
			{
				{ m_Camera.ubo.gfxApiResourceHandle, 0, m_Camera.ubo.desc.sizeBytes }
			}
		});

	DescriptorBinding& meshDescriptorBinding = m_TriangleMesh.getDescriptorBinding();
	meshDescriptorBinding.bindingNumber = 1;
	perFrameDescriptorSet.layout.bindings.push_back({ meshDescriptorBinding });

	perFrameDescriptorSet.layout.bindings.push_back(
		{
			.debugName = "Texture",
			.bindingNumber = 2,
			.descriptorCount = 1,
			.descriptorType = DescriptorType::COMBINED_IMAGE_SAMPLER,
			.shaderStages = ShaderStageFlag::SHADER_STAGE_FRAGMENT,
			.imageDescriptorData
			{
				{ m_Texture.gfxApiResourceHandle, ImageLayout::SHADER_READ_ONLY }
			}
		});
	
	m_VertexShader_Mesh.desc =
	{
		.stage = ShaderStage::SHADER_STAGE_VERTEX,
		.shaderFilename = "Default.vert.hlsl",
		.descriptorSets = { perFrameDescriptorSet }
	};

	pRenderBackend->createShader(m_VertexShader_Mesh);

	m_FragmentShader_Textured.desc =
	{
		.stage = ShaderStage::SHADER_STAGE_FRAGMENT,
		.shaderFilename = "TexturedMesh.frag.hlsl",
		.descriptorSets { perFrameDescriptorSet }
	};

	pRenderBackend->createShader(m_FragmentShader_Textured);

	m_TexturedMeshGraphicsPipeline.debugName = "Textured Mesh Graphics Pipeline";
	m_TexturedMeshGraphicsPipeline.desc.vertexInputState.vertexBindings = { VertexDesc::binding };
	m_TexturedMeshGraphicsPipeline.desc.vertexInputState.vertexAttributes = { VertexDesc::attributePosition, VertexDesc::attributeTexCoord };

	m_TexturedMeshGraphicsPipeline.desc.VS = m_VertexShader_Mesh.gfxApiResourceHandle;
	m_TexturedMeshGraphicsPipeline.desc.FS = m_FragmentShader_Textured.gfxApiResourceHandle;

	RenderPassDesc renderPass;
	renderPass.colorFormats = { pRenderBackend->getSwapchainFormat() };
	pRenderBackend->createGraphicsPipeline(m_TexturedMeshGraphicsPipeline, renderPass);
}

void TexturedTriangleSample::update(float dt)
{
	EngineImGui::update(dt);
	BaseSampleApp::update(dt);
	InputManager& input = InputManager::getInstance();
}

void TexturedTriangleSample::render()
{
	const ViewportDesc viewportDesc{ .width = static_cast<float>(pRenderBackend->getSwapchainWidth()), .height = static_cast<float>(pRenderBackend->getSwapchainHeight()) };
	const Rect scissorDesc{ .width = pRenderBackend->getSwapchainWidth(), .height = pRenderBackend->getSwapchainHeight() };

	CommandBuffer cmdBuffer;
	pRenderBackend->beginFrameCommandBuffer(cmdBuffer, QueueFamily::QF_GRAPHICS);
	pRenderBackend->beginRenderPassSwapchain();
	pRenderBackend->setViewports(1, &viewportDesc);
	pRenderBackend->setScissors(1, &scissorDesc);
	// Bind pipeline
	pRenderBackend->bindPipeline(cmdBuffer, m_TexturedMeshGraphicsPipeline);
	// Bind Vertex buffer
	pRenderBackend->bindVertexBuffer(cmdBuffer, m_TriangleMesh.getVertexBuffer());
	// Draw mesh
	pRenderBackend->draw(m_TriangleMesh.getVertexCount(), 0, m_TriangleMesh.getInstanceCount(), 0);

	EngineImGui::render(cmdBuffer);

	pRenderBackend->endRenderPass();
	pRenderBackend->submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void TexturedTriangleSample::onWindowSizeChanged(uint32_t width, uint32_t height)
{
	BaseSampleApp::onWindowSizeChanged(width, height);
}

void TexturedTriangleSample::onMouseMove(uint32_t x, uint32_t y)
{
	BaseSampleApp::onMouseMove(x, y);
}

void TexturedTriangleSample::onLeftMouseButtonDown(uint32_t x, uint32_t y)
{
	BaseSampleApp::onLeftMouseButtonDown(x, y);
}

void TexturedTriangleSample::cleanup()
{
	EngineImGui::cleanup();
}

int main()
{
	TexturedTriangleSample app;
	app.init("TexturedTriangleSample");
	app.runMainLoop();
}
