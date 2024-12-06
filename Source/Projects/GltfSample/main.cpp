#include <Core/App/BaseSampleApp.h>
#include <Core/EngineImGui.h>

#include <Core/Graphics/Gltf.hpp>
#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/Renderers/ForwardRenderer.hpp>
#include <Core/Graphics/Renderers/DebugMeshes.hpp>
#include <Core/Util/Utils.h>
#include <Core/Graphics/FrameData.hpp>

static constexpr uint32_t renderWidth = 1280;
static constexpr uint32_t renderHeight = 720;
static constexpr float renderAspectRatio = (float)renderWidth / renderHeight;

class GltfSample : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void update(float dt) override;
	void render() override;
	void onWindowSizeChanged(uint32_t width, uint32_t height) override;
	void onMouseMove(uint32_t x, uint32_t y) override;
	void onLeftMouseButtonDown(uint32_t x, uint32_t y) override;
	void cleanup() override;

	void UI_SceneViewport();
	void UI_ShaderEditor();
	void displayUI();

protected:
	GLTFScene m_GltfModel;
	
	Shader m_VS;
	Shader m_FS;

	ForwardRenderer m_ForwardRenderer;
	std::vector<DescriptorSet> m_FrameDescriptorSet;

	DescriptorSetLayout m_FrameDescriptorSetLayout;

	DebugLineRenderer m_DebugMeshRenderer;

	bool m_IsViewportHovered = false;

	FrameData m_FrameData;

	void createFrameData();
	void updateFrameData();

	glm::vec2 m_sceneViewportMousePos;
	glm::vec2 m_sceneViewportWindowSize;
};

void GltfSample::sampleInit()
{
	EngineImGui::init(App::pWindow->getHandle(), App::pRenderBackend.get());
	printf("Initializing GltfSample\n");
	DebugMeshes::init(*pRenderBackend);

	createFrameData();

	m_GltfModel.createFromFile(*pRenderBackend, "sponza-gltf-pbr/sponza.glb", GLTFLoadOption::LOAD_OPTION_FLIP_Y_COORD);
	DebugMeshes::getMesh(DebugMeshes::CUBE).updateGPUInstanceBuffer();

	
	/* Create a descriptor set for data constant in a frame */
	for (size_t frameIdx = 0; frameIdx < RenderBackend::NUM_FRAMES_IN_FLIGHT; frameIdx++)
	{
		m_FrameDescriptorSet.push_back(DescriptorSet());
		m_FrameDescriptorSet.back().desc.layout.bindings = 
		{
			{ "Descriptor Binding : Camera UBO", 0, 1, DescriptorType::UNIFORM_BUFFER , ShaderStage::SHADER_STAGE_VERTEX, { { m_FrameData.GPUData.uniformBuffer.gfxApiResourceHandle, 0, m_FrameData.GPUData.uniformBuffer.desc.sizeBytes }} }
		};
		pRenderBackend->createDescriptorSet(m_FrameDescriptorSet.back());
	}

	std::array<DescriptorSetLayout, 3> descriptorSetLayouts = 
	{ 
		m_FrameDescriptorSet[0].desc.layout,
		Mesh::getOrCreateDescriptorSetLayout(*pRenderBackend),
		m_GltfModel.getDescriptorSetLayout(),
	};

	std::array<PushConstantRange, 1> pushConstantRanges =
	{
		GLTFPrimitive::pushConstantRange
	};

	m_ForwardRenderer.init(*pRenderBackend, renderWidth, renderHeight, descriptorSetLayouts, pushConstantRanges);

	m_DebugMeshRenderer.init(*pRenderBackend, descriptorSetLayouts, m_ForwardRenderer.getColorAttachment(), m_ForwardRenderer.getDepthAttachment());
	m_Camera.setAspectRatio(renderAspectRatio);
}

void GltfSample::displayUI()
{
	UI_SceneViewport();
	UI_ShaderEditor();
	m_ForwardRenderer.displayUI();
}

void GltfSample::update(float dt)
{
	m_CanMoveCamera = (EngineImGui::wantCaptureMouse() && m_IsViewportHovered);
	EngineImGui::update(dt);
	BaseSampleApp::update(dt);
	InputManager& input = InputManager::getInstance();
	m_Camera.update(m_CanMoveCamera, dt);
	displayUI();
}

void GltfSample::render()
{
	RenderBackend& renderBackend = *pRenderBackend;

	CommandBuffer cmdBuffer;

	pRenderBackend->beginFrameCommandBuffer(cmdBuffer, QueueFamily::QF_GRAPHICS);

	updateFrameData();

	/* Render to offscreen buffers */
	{
		m_ForwardRenderer.bindPipeline(renderBackend, cmdBuffer);
		pRenderBackend->bindDescriptorSet(cmdBuffer, 0, m_ForwardRenderer.getGraphicsPipeline(), m_FrameDescriptorSet[pRenderBackend->getCurrentFrameIndex()]);
		pRenderBackend->setPolygonMode(PolygonMode::FILL);
		m_ForwardRenderer.beginRenderPass(renderBackend, cmdBuffer);

		m_GltfModel.draw(renderBackend, m_ForwardRenderer.getGraphicsPipeline(), cmdBuffer);

		m_ForwardRenderer.endRenderPass(renderBackend, cmdBuffer);

		{
			/* Draw debug meshes */
			m_DebugMeshRenderer.bindPipeline(renderBackend, cmdBuffer);
			m_DebugMeshRenderer.beginRenderPass(renderBackend, cmdBuffer);
			pRenderBackend->bindDescriptorSet(cmdBuffer, 0, m_DebugMeshRenderer.getGraphicsPipeline(), m_FrameDescriptorSet[pRenderBackend->getCurrentFrameIndex()]);
			pRenderBackend->bindDescriptorSet(cmdBuffer, 1, m_DebugMeshRenderer.getGraphicsPipeline(), DebugMeshes::getMesh(DebugMeshes::CUBE).getDescriptorSet());	
			DebugMeshes::draw(DebugMeshes::CUBE, renderBackend, cmdBuffer);
			m_DebugMeshRenderer.endRenderPass(renderBackend, cmdBuffer);	
		}

	}

	/* Render to swapchain */
	{
		const ViewportDesc viewportDesc{ .width = static_cast<float>(pRenderBackend->getSwapchainWidth()), .height = static_cast<float>(pRenderBackend->getSwapchainHeight()) };
		const Rect scissorDesc{ .width = pRenderBackend->getSwapchainWidth(), .height = pRenderBackend->getSwapchainHeight() };
		pRenderBackend->beginRenderPassSwapchain();
		pRenderBackend->setViewports(1, &viewportDesc);
		pRenderBackend->setScissors(1, &scissorDesc);
		EngineImGui::render(cmdBuffer);
		pRenderBackend->endRenderPass();
	}

	pRenderBackend->submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void GltfSample::onWindowSizeChanged(uint32_t width, uint32_t height)
{
	BaseSampleApp::onWindowSizeChanged(width, height);
}

void GltfSample::onMouseMove(uint32_t x, uint32_t y)
{
	BaseSampleApp::onMouseMove(x, y);
}

void GltfSample::onLeftMouseButtonDown(uint32_t x, uint32_t y)
{
	BaseSampleApp::onLeftMouseButtonDown(x, y);

	/* Mouse picking tests */
	{
		glm::vec3 ndcMousePos = glm::vec3((m_sceneViewportMousePos / glm::max(glm::vec2(1.0f), m_sceneViewportWindowSize)) * 2.0f - 1.0f, 1.0f);
		glm::vec4 clipMousePos = glm::vec4(ndcMousePos.x, ndcMousePos.y, 1.0f, 1.0f);
		glm::vec4 viewMousePos = glm::inverse(m_Camera.getProjection()) * glm::vec4(ndcMousePos, 1.0f);
		glm::vec4 rayViewSpace = glm::vec4(viewMousePos.x, viewMousePos.y, -1.0f, 0.0f);
		glm::vec4 rayWorldSpace = glm::inverse(m_Camera.getView()) * rayViewSpace;
		rayWorldSpace = glm::normalize(rayWorldSpace);

		glm::mat4 m = glm::identity<glm::mat4>();
		m = glm::translate(m, glm::vec3(m_Camera.controller.getPosition() + 10.0f * glm::vec3(rayWorldSpace)));
		m = glm::scale(m, glm::vec3(0.5, 0.5, 0.5));

		DebugMeshes::addDebugCube(m);

		DebugMeshes::getMesh(DebugMeshes::CUBE).updateGPUInstanceBuffer();
	}

}

void GltfSample::UI_SceneViewport()
{
	EngineImGui::beginWindow("Scene Viewport", UIWindowFlags::WF_NONE);
	EngineImGui::image(m_ForwardRenderer.getColorAttachmentTexture(), "Forward Renderer Color Attachment");
	m_IsViewportHovered = EngineImGui::isItemHovered();

	m_sceneViewportMousePos = EngineImGui::getMousePosInsideWindow();
	m_sceneViewportWindowSize = EngineImGui::getWindowSize();

	EngineImGui::endWindow();

	EngineImGui::beginWindow("Inspector");

	if (EngineImGui::beginTabBar("Settings#left_tabs_bar"))
	{
		if (EngineImGui::beginTabItem("Scene"))
		{
			EngineImGui::text("Item A");
			EngineImGui::text("Item B");
			EngineImGui::text("Item D");
			EngineImGui::text("Item D");

			EngineImGui::endTabItem();
		}

		if (EngineImGui::beginTabItem("Camera"))
		{
			m_Camera.displayUI();

			EngineImGui::endTabItem();
		}

		EngineImGui::endTabBar();
	}
	EngineImGui::endWindow();
}

void GltfSample::UI_ShaderEditor()
{
	static std::string path = GenericUtils::getWorkingDirectoryPath() + "/Assets/Shaders/Default.vert.hlsl";
	TextEditorUI::render(path);
}

void GltfSample::cleanup()
{
	EngineImGui::cleanup();
}

void GltfSample::createFrameData()
{
	m_FrameData.GPUData.uniformBuffer.desc.usageFlags = BufferDesc::UNIFORM_BUFFER;
	m_FrameData.GPUData.uniformBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
	m_FrameData.GPUData.uniformBuffer.desc.sizeBytes = sizeof(FrameData::CPUData);
	pRenderBackend->createBuffer(m_FrameData.GPUData.uniformBuffer, &m_FrameData.CPUData, sizeof(FrameData::CPUData));
}

void GltfSample::updateFrameData()
{
	m_FrameData.CPUData.viewProjection = m_Camera.getProjection() * m_Camera.getView();
	m_FrameData.CPUData.viewInv = glm::inverse(m_Camera.getView());
	m_FrameData.CPUData.projectionInv = glm::inverse(m_Camera.getProjection());
	m_FrameData.CPUData.dt = Timer::getTime();
	memcpy(m_FrameData.GPUData.uniformBuffer.mapPtr, &m_FrameData.CPUData, sizeof(m_FrameData.CPUData));
}

int main()
{
	GltfSample app;
	app.init("GltfSample");
	app.runMainLoop();
}
