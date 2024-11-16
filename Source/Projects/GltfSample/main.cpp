#include <Core/App/BaseSampleApp.h>
#include <Core/EngineImGui.h>

#include <Core/Graphics/Gltf.hpp>
#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/Renderers/ForwardRenderer.hpp>
#include <Core/Graphics/Renderers/DebugMeshes.hpp>
#include <Core/Util/Utils.h>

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
	GLTFModel m_GltfModel;
	
	Shader m_VS;
	Shader m_FS;

	ForwardRenderer m_ForwardRenderer;
	DescriptorSet frameDescriptorSet;
	DebugLineRenderer m_DebugMeshRenderer;

	bool m_IsViewportHovered = false;
};

void GltfSample::sampleInit()
{
	EngineImGui::init(App::pWindow->getHandle(), App::pRenderBackend.get());
	printf("Initializing GltfSample\n");
	DebugMeshes::init(*pRenderBackend);

	m_GltfModel.createFromFile(*pRenderBackend, "sponza-gltf-pbr/sponza.glb", GltfLoadOption::LOAD_OPTION_FLIP_Y_COORD);

	// Frame Descriptor Set
	frameDescriptorSet.desc.layout.bindings.push_back
	(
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
		}
	);
	pRenderBackend->createDescriptorSet(frameDescriptorSet);

	std::array<DescriptorSetLayout, 2> descriptorSetLayouts = { frameDescriptorSet.desc.layout,	m_GltfModel.mesh.getOrCreateDescriptorSetLayout(*pRenderBackend) };
	m_ForwardRenderer.init(*pRenderBackend, descriptorSetLayouts, renderWidth, renderHeight);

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
}

void GltfSample::render()
{
	RenderBackend& renderBackend = *pRenderBackend;

	CommandBuffer cmdBuffer;
	pRenderBackend->beginFrameCommandBuffer(cmdBuffer, QueueFamily::QF_GRAPHICS);

	/* Render to offscreen buffers */
	{
		m_ForwardRenderer.bindPipeline(renderBackend, cmdBuffer);
		pRenderBackend->bindDescriptorSet(cmdBuffer, 0, m_ForwardRenderer.getGraphicsPipeline(), frameDescriptorSet);
		pRenderBackend->bindDescriptorSet(cmdBuffer, 1, m_ForwardRenderer.getGraphicsPipeline(), m_GltfModel.mesh.getDescriptorSet());
		pRenderBackend->setPolygonMode(PolygonMode::FILL);
		m_ForwardRenderer.beginRenderPass(renderBackend, cmdBuffer);
		m_GltfModel.draw(renderBackend, cmdBuffer);
		m_ForwardRenderer.endRenderPass(renderBackend, cmdBuffer);

		{
			/* Draw debug meshes */
			m_DebugMeshRenderer.bindPipeline(renderBackend, cmdBuffer);
			m_DebugMeshRenderer.beginRenderPass(renderBackend, cmdBuffer);
			pRenderBackend->bindDescriptorSet(cmdBuffer, 1, m_ForwardRenderer.getGraphicsPipeline(), DebugMeshes::getMesh(DebugMeshes::CUBE).getDescriptorSet());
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

int main()
{
	GltfSample app;
	app.init("GltfSample");
	app.runMainLoop();
}
