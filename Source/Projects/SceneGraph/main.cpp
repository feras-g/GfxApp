#include <Core/App/BaseSampleApp.h>
#include <Core/SceneGraph/SceneNode.hpp>
#include <Core/Graphics/Renderers/ForwardRenderer.hpp>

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

	SceneNode m_Sponza;

	GLTFScene m_GltfSponza;

	ForwardRenderer m_ForwardRenderer;
};

void SceneGraphSample::sampleInit()
{
	RenderBackend& renderBackend = m_pEngine->getRenderBackendRef();
	if (m_GltfSponza.createFromFile(renderBackend, "sponza-gltf-pbr/sponza.glb", SceneLoadOption::LOAD_OPTION_NONE))
	{
		m_Sponza = SceneNode(&m_GltfSponza.meshes[0]);
		m_World.AddChild(&m_Sponza);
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
	BaseSampleApp::update(deltaTimeMs, timeMs);
	static Sampler clampLinearSampler = m_pEngine->getRenderBackendRef().GetSampler(SamplerType::CLAMP_LINEAR);
	UI::showSceneViewport(*m_CommonRenderResources.pActiveCamera, m_CommonRenderResources.offscreenColorAttachment[m_pEngine->getRenderBackendRef().getCurrentFrameIndex()].texture, clampLinearSampler);
	
	std::array<std::pair<const char*, double>, 2> statistics =
	{
		{
			{ "Frame count", m_pRenderBackend->getSubmittedFramesCount() },
			{ "CPU Frame time", deltaTimeMs }
		}
	};
	
	UI::showRenderStatistics(statistics);

	m_CanUpdateCamera = UI::isMouseOverViewport();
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

			m_ForwardRenderer.endRenderPass(renderBackend, cmdBuffer);
		}

		{
			renderBackend.beginRenderPassSwapchain();
			UIManager::render(cmdBuffer);
			renderBackend.endRenderPass();
		}
	}

	renderBackend.submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void SceneGraphSample::cleanup()
{
	m_pRenderBackend->waitIdleGPU();
	BaseSampleApp::cleanup();
}

int main()
{
	SceneGraphSample app;
	app.init("SceneGraphSample");
	app.runMainLoop();
}
