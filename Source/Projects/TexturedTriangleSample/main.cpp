#include <Core/App/BaseSampleApp.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <Core/EngineImGui.h>

class TexturedTriangleSample : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void update(float dt) override;
	void render() override;
	void onWindowSizeChanged(uint32_t width, uint32_t height) override;
	void cleanup() override;

protected:
	Shader m_VS_Mesh;
	Shader m_FS_Textured;

	Texture m_checkerboardTexture;
	GraphicsPipeline m_TexturedMeshGraphicsPipeline;

	struct Camera
	{
		Buffer ubo;

		glm::vec3 pos{ 0.0f, 0.0f, 0.0f };
		glm::vec3 target{ 0.0f, 0.0f, -1.0f };
		glm::vec3 up{ 0.0f, 1.0f, 1.0f };

		float aspectRatio = 1.0f;

		/* Camera shader info needs to be updated */
		bool dirty = false;

		struct ShaderInfo
		{
			glm::mat4 view;
			glm::mat4 projection;
		} shaderInfo;

		void showUI()
		{
			dirty |= EngineImGui::inputDragVec3("Pos", glm::value_ptr(pos), 0.01f);
			dirty |= EngineImGui::inputDragVec3("Target", glm::value_ptr(target), 0.01f);
			dirty |= EngineImGui::inputDragMat4x4("View", glm::value_ptr(shaderInfo.view), 0.01f);
			dirty |= EngineImGui::inputDragMat4x4("Projection", glm::value_ptr(shaderInfo.projection), 0.01f);
		}

	} m_Camera;

	struct SimpleMaterial
	{
		Texture albedo;
	};
	
	struct SimpleMesh
	{
		struct ShaderInfo
		{
			glm::mat4 model = glm::identity<glm::mat4>();
		} shaderInfo;

		Buffer ubo;

		Buffer vertexBuffer;
		SimpleMaterial material;
	};

	SimpleMesh m_TriangleMesh;
};

void TexturedTriangleSample::sampleInit()
{
	EngineImGui::init(App::window->getHandle(), App::renderBackend.get());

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

	m_checkerboardTexture.debugName = "Checkerboard Texture";
	m_checkerboardTexture.desc.width = 256;
	m_checkerboardTexture.desc.height = 256;
	m_checkerboardTexture.desc.format = Format::R8_UINT;
	m_checkerboardTexture.desc.arrayLayers = 1;
	m_checkerboardTexture.desc.imageUsage = ImageUsage::USAGE_SAMPLED;
	m_checkerboardTexture.desc.imageAspect = ImageAspect::ASPECT_COLOR;
	renderBackend->createTexture(m_checkerboardTexture, pixelData.data(), pixelData.size());

	// Camera UBO
	m_Camera.shaderInfo.view = glm::lookAt(m_Camera.pos, m_Camera.target, m_Camera.up);
	m_Camera.shaderInfo.projection = glm::perspective(glm::radians(60.0f), window->getAspectRatio(), 0.1f, 100.0f);

	m_Camera.ubo.debugName = "CameraInfo UBO";
	m_Camera.ubo.desc.usageFlags = BufferDesc::Usage::UNIFORM_BUFFER;
	m_Camera.ubo.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
	m_Camera.ubo.desc.size = sizeof(m_Camera.shaderInfo);
	
	renderBackend->createBuffer(m_Camera.ubo, &m_Camera.shaderInfo, sizeof(m_Camera.shaderInfo));

	DescriptorSetLayout perFrameDescriptorSet;
	perFrameDescriptorSet.bindings.push_back(
		{
			.debugName = "Descriptor Binding : Camera UBO",
			.bindingNumber = 0,
			.descriptorCount = 1,
			.descriptorType = DescriptorType::UNIFORM_BUFFER,
			.shaderStages = ShaderStageFlag::SHADER_STAGE_VERTEX,
			.bufferDescriptorData
			{
				{ m_Camera.ubo.gfxApiResourceHandle, 0, m_Camera.ubo.desc.size }
			}
		});

	// Mesh Info UBO
	m_TriangleMesh.ubo.debugName = "MeshInfo UBO";
	m_TriangleMesh.ubo.desc.usageFlags = BufferDesc::Usage::UNIFORM_BUFFER;
	m_TriangleMesh.ubo.desc.size = sizeof(m_TriangleMesh.shaderInfo);
	renderBackend->createBuffer(m_TriangleMesh.ubo, &m_TriangleMesh.shaderInfo, sizeof(m_TriangleMesh.shaderInfo));

	perFrameDescriptorSet.bindings.push_back(
		{
			.debugName = "Descriptor Binding : Mesh Info UBO",
			.bindingNumber = 1,
			.descriptorCount = 1,
			.descriptorType = DescriptorType::UNIFORM_BUFFER,
			.shaderStages = ShaderStageFlag::SHADER_STAGE_VERTEX,
			.bufferDescriptorData
			{
				{ m_TriangleMesh.ubo.gfxApiResourceHandle, 0, m_TriangleMesh.ubo.desc.size }
			}
		});

	//perFrameDescriptorSet.bindings.push_back(
	//	{
	//		.debugName = "Model Texture",
	//		.bindingNumber = 1,
	//		.descriptorCount = 1,
	//		.descriptorType = DescriptorType::COMBINED_IMAGE_SAMPLER,
	//		.shaderStages = ShaderStageFlag::SHADER_STAGE_FRAGMENT,
	//		.imageDescriptorData
	//		{
	//			{ m_checkerboardTexture.gfxApiResourceHandle, ImageLayout::SHADER_READ_ONLY }
	//		}
	//	});
	
	m_VS_Mesh.desc =
	{
		.stage = ShaderStage::SHADER_STAGE_VERTEX,
		.shaderFilename = "Default.vert.hlsl",
		.descriptorSetLayouts =
		{
			perFrameDescriptorSet,
		}
	};

	renderBackend->createShader(m_VS_Mesh);

	m_FS_Textured.desc =
	{
		.stage = ShaderStage::SHADER_STAGE_FRAGMENT,
		.shaderFilename = "TexturedMesh.frag.hlsl",
		.descriptorSetLayouts
		{
			perFrameDescriptorSet
		}
	};

	renderBackend->createShader(m_FS_Textured);

	m_TexturedMeshGraphicsPipeline.debugName = "Textured Mesh Graphics Pipeline";

	struct Vertex
	{
		glm::vec4 pos;
		glm::vec2 uv;
	};


	std::array<Vertex, 3> triangleVertices
	{
		Vertex{.pos = {  1.0f,  1.0f, 0.0f, 1.0f }, .uv = { 0.0f,  0.0f }},	// bottom right
		Vertex{.pos = {  0.0f, -1.0f, 0.0f, 1.0f }, .uv = { 0.5f,  1.0f }}, // up
		Vertex{.pos = {  -1.0f,  1.0f, 0.0f, 1.0f }, .uv = { 1.0f,  0.0f }}, // bottom left
	};

	m_TriangleMesh.vertexBuffer.desc.usageFlags = BufferDesc::Usage::VERTEX_BUFFER;
	m_TriangleMesh.vertexBuffer.desc.size  = triangleVertices.size() * sizeof(Vertex);
	renderBackend->createBuffer(m_TriangleMesh.vertexBuffer, triangleVertices.data(), triangleVertices.size() * sizeof(Vertex));

	m_TexturedMeshGraphicsPipeline.desc.vertexInputState.vertexBindings =
	{
		{
			.index = 0,
			.stride = sizeof(Vertex),
			.inputRate = VertexInputRate::PER_VERTEX,
		}
	};

	m_TexturedMeshGraphicsPipeline.desc.vertexInputState.vertexAttributes =
	{
		// pos
		VertexInputAttributeDesc
		{
			.bindingIndex = 0,
			.location = 0,
			.offset = 0,
			.format = Format::R32G32B32A32_SFLOAT,
		},
		// uv
		VertexInputAttributeDesc
		{
			.bindingIndex = 0,
			.location = 1,
			.offset = GetFormatSizeInBytes(Format::R32G32B32A32_SFLOAT),
			.format = Format::R32G32_SFLOAT,
		}
	};

	m_TexturedMeshGraphicsPipeline.desc.VS = m_VS_Mesh.gfxApiResourceHandle;
	m_TexturedMeshGraphicsPipeline.desc.FS = m_FS_Textured.gfxApiResourceHandle;

	RenderPassDesc renderPass;
	renderPass.colorFormats = { renderBackend->getSwapchainFormat() };
	renderBackend->createGraphicsPipeline(m_TexturedMeshGraphicsPipeline, renderPass);
}

void TexturedTriangleSample::update(float dt)
{
	BaseSampleApp::update(dt);
	EngineImGui::update(dt);

	m_Camera.showUI();

	if (m_Camera.dirty)
	{
		m_Camera.shaderInfo.view = glm::lookAt(m_Camera.pos, m_Camera.target, m_Camera.up);
		m_Camera.shaderInfo.projection = glm::perspective(glm::radians(60.0f), window->getAspectRatio(), 0.1f, 100.0f);
		memcpy(m_Camera.ubo.mapPtr, &m_Camera.shaderInfo, sizeof(Camera::ShaderInfo));
		m_Camera.dirty = false;
	}
}

void TexturedTriangleSample::render()
{
	const ViewportDesc viewportDesc{ .width = static_cast<float>(renderBackend->getSwapchainWidth()), .height = static_cast<float>(renderBackend->getSwapchainHeight()) };
	const Rect scissorDesc{ .width = renderBackend->getSwapchainWidth(), .height = renderBackend->getSwapchainHeight() };

	CommandBuffer cmdBuffer;
	renderBackend->beginFrameCommandBuffer(cmdBuffer, QueueFamily::QF_GRAPHICS);
	renderBackend->beginRenderPassSwapchain();
	renderBackend->setViewports(1, &viewportDesc);
	renderBackend->setScissors(1, &scissorDesc);
	// Bind pipeline
	renderBackend->bindPipeline(cmdBuffer, m_TexturedMeshGraphicsPipeline);
	// Bind Vertex buffer
	renderBackend->bindVertexBuffer(cmdBuffer, m_TriangleMesh.vertexBuffer);
	// Draw mesh
	renderBackend->draw(3, 0);

	EngineImGui::render(cmdBuffer);

	renderBackend->endRenderPass();
	renderBackend->submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void TexturedTriangleSample::onWindowSizeChanged(uint32_t width, uint32_t height)
{
	App::onWindowSizeChanged(width, height);
	m_Camera.dirty = true;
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
