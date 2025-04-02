#include <Core/App/BaseSampleApp.h>
#include <Core/EngineImGui.h>
#include <Core/SceneGraph/SceneNode.hpp>
#include <Core/Graphics/Renderers/ForwardRenderer.hpp>

// TODO : Set debug name for all vulkan resources

class SceneGraphSample : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void update(float deltaTimeMs, float timeMs) override;
	void render() override;
	void cleanup() override;

	void initRenderers();
protected:
	SceneNode m_World;
	GLTFScene m_GltfCube;
	SceneNode m_CubeNode;
	ForwardRenderer m_ForwardRenderer;
};

void SceneGraphSample::sampleInit()
{
	EngineImGui::init(m_pEngine->getWindowRef().getHandle(), *m_pRenderBackend);
	
	RenderBackend& renderBackend = m_pEngine->getRenderBackendRef();
	if (m_GltfCube.createFromFile(renderBackend, "basic_geometry/unit_cube.glb", SceneLoadOption::LOAD_OPTION_NONE))
	{
		m_CubeNode = SceneNode(&m_GltfCube.meshes[0]);
		m_CubeNode.SetScale(2, 5, 2);
		m_World.AddChild(&m_CubeNode);
	}

	initRenderers();

	LOG_INFO("Initialized SceneGraphSample");
}

void SceneGraphSample::initRenderers()
{
	RenderBackend& renderBackend = m_pEngine->getRenderBackendRef();

	GLTFScene::createDescriptorSetLayouts(renderBackend);

	m_ForwardRenderer.init(renderBackend, m_CommonRenderResources, GLTFScene::s_StaticMeshDescriptorSetLayout, GLTFScene::s_SkinnedMeshDescriptorSetLayout, { GltfMeshPrimitive::pushConstantRange });
}

void SceneGraphSample::update(float deltaTimeMs, float timeMs)
{
	EngineImGui::beginFrame();
	static Sampler clampLinearSampler = m_pEngine->getRenderBackendRef().GetSampler(SamplerType::CLAMP_LINEAR);
	UI::renderSceneViewport(*m_CommonRenderResources.pActiveCamera, m_CommonRenderResources.offscreenColorAttachment[m_pEngine->getRenderBackendRef().getCurrentFrameIndex()].texture, clampLinearSampler);

	m_CanUpdateCamera = UI::isViewportHovered || (m_CommonRenderResources.pActiveCamera == &m_EditorCamera);
	m_CommonRenderResources.updateFrameData(m_CanUpdateCamera, deltaTimeMs);

	m_World.Update(timeMs);
}

void SceneGraphSample::render()
{
	RenderBackend& renderBackend = m_pEngine->getRenderBackendRef();
	CommandBuffer cmdBuffer = renderBackend.beginFrameCommandBuffer(QueueFamily::QF_GRAPHICS);

	{
		const ViewportDesc viewportDesc{ .width = static_cast<float>(renderBackend.swapchain->desc.width), .height = static_cast<float>(renderBackend.swapchain->desc.height) };
		const Rect scissorDesc{ .width = renderBackend.swapchain->desc.width, .height = renderBackend.swapchain->desc.height };
		DescriptorSet& frameDescriptorSet = m_CommonRenderResources.perFrameData[renderBackend.getCurrentFrameIndex()].descriptorSet;

		{
			m_ForwardRenderer.beginRenderPass(renderBackend, cmdBuffer);
			m_ForwardRenderer.bindStaticMeshPipeline(renderBackend, cmdBuffer);

			renderBackend.bindDescriptorSet(cmdBuffer, 0, m_ForwardRenderer.getStaticMeshGraphicsPipeline(), frameDescriptorSet);
			renderBackend.bindDescriptorSet(cmdBuffer, 2, m_ForwardRenderer.getStaticMeshGraphicsPipeline(), GLTFScene::m_StaticSceneDescriptorSet);

			m_World.Draw(renderBackend, cmdBuffer, m_ForwardRenderer.getStaticMeshGraphicsPipeline());
			for (std::vector<SceneNode*>::const_iterator child = m_World.childrenBegin(); child != m_World.childrenEnd(); child++)
			{
				(*child)->Draw(renderBackend, cmdBuffer, m_ForwardRenderer.getStaticMeshGraphicsPipeline());
			}

			m_ForwardRenderer.endRenderPass(renderBackend, cmdBuffer);
		}

		{
			renderBackend.beginRenderPassSwapchain();
			EngineImGui::render(cmdBuffer);
			renderBackend.endRenderPass();
		}
	}

	renderBackend.submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void SceneGraphSample::cleanup()
{
	m_pRenderBackend->waitIdleGPU();
	EngineImGui::cleanup();
	App::cleanup();
}

int main()
{
	SceneGraphSample app;
	app.init("SceneGraphSample");
	app.runMainLoop();
}
