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
	void displayUI();
	void cleanup() override;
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
};

void GltfSample::sampleInit()
{
	EngineImGui::init(App::pWindow->getHandle(), App::pRenderBackend.get());
	printf("Initializing GltfSample\n");
	DebugMeshes::init(*pRenderBackend);

	createFrameData();

	m_GltfModel.createFromFile(*pRenderBackend, "pica_pica_robot/scene.gltf", GLTFLoadOption::LOAD_OPTION_FLIP_Y_COORD);
	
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

void GltfSample::update(float dt)
{
	EngineImGui::update(dt);
	BaseSampleApp::m_CanMoveCamera = (EngineImGui::wantCaptureMouse() && m_IsViewportHovered);
	BaseSampleApp::update(dt);
	InputManager& input = InputManager::getInstance();
	displayUI();
	m_ForwardRenderer.displayUI();
	m_Camera.update(dt);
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
}

void GltfSample::displayUI()
{
	EngineImGui::beginWindow("Viewport", UIWindowFlags::WF_NONE);
	EngineImGui::image(m_ForwardRenderer.getColorAttachmentTexture(), "Forward Renderer Color Attachment");
	m_IsViewportHovered = EngineImGui::isItemHovered();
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
