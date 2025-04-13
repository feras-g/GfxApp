#include <Core/App/BaseSampleApp.h>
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
	SceneNode m_CarBody;
	SceneNode m_CarWheelBackLeft;
	SceneNode m_CarWheelBackRight;
	SceneNode m_CarWheelFrontLeft;
	SceneNode m_CarWheelFrontRight;
	SceneNode m_SceneGrid;

	ForwardRenderer m_ForwardRenderer;
};

void SceneGraphSample::sampleInit()
{
	RenderBackend& renderBackend = m_pEngine->getRenderBackendRef();
	if (m_GltfCube.createFromFile(renderBackend, "basic_geometry/unit_cube.glb", SceneLoadOption::LOAD_OPTION_NONE))
	{
		m_CarBody = SceneNode(&m_GltfCube.meshes[0]);
		m_CarBody.SetTranslation(0, 5, 0);
		m_World.AddChild(&m_CarBody);


		m_SceneGrid = SceneNode(&m_GltfCube.meshes[0]);
		m_SceneGrid.SetTranslation(0, 0, 0);
		m_SceneGrid.SetScale(100, 0.1f, 100);

		m_World.AddChild(&m_SceneGrid);

		m_CarWheelBackLeft = SceneNode(&m_GltfCube.meshes[0]);
		m_CarWheelBackLeft.SetTranslation(-3, -3, -3);
		m_CarWheelBackLeft.SetScale(1, 1, 1);

		m_CarWheelBackRight = SceneNode(&m_GltfCube.meshes[0]);
		m_CarWheelBackRight.SetTranslation(3, -3, -3);
		m_CarWheelBackRight.SetScale(1, 1, 1);

		m_CarWheelFrontLeft = SceneNode(&m_GltfCube.meshes[0]);
		m_CarWheelFrontLeft.SetTranslation(-3, -3, 3);
		m_CarWheelFrontLeft.SetScale(1, 1, 1);

		m_CarWheelFrontRight = SceneNode(&m_GltfCube.meshes[0]);
		m_CarWheelFrontRight.SetTranslation(3, -3, 3);
		m_CarWheelFrontRight.SetScale(1, 1, 1);

		m_CarBody.AddChild(&m_CarWheelBackLeft);
		m_CarBody.AddChild(&m_CarWheelBackRight);
		m_CarBody.AddChild(&m_CarWheelFrontLeft);
		m_CarBody.AddChild(&m_CarWheelFrontRight);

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
	UI::renderSceneViewport(*m_CommonRenderResources.pActiveCamera, m_CommonRenderResources.offscreenColorAttachment[m_pEngine->getRenderBackendRef().getCurrentFrameIndex()].texture, clampLinearSampler);
	
	std::array<std::pair<const char*, double>, 2> statistics =
	{
		{
			{ "Frame count", m_pRenderBackend->getSubmittedFramesCount() },
			{ "CPU Frame time", deltaTimeMs }
		}
	};
	
	UI::renderStatistics(statistics);

	m_CanUpdateCamera = UI::isMouseOverViewport() || (not UI::isMouseOverGizmo()) || m_CommonRenderResources.pActiveCamera->hasUpdatedCameraInEditor();
	m_CommonRenderResources.updateFrameData(m_CanUpdateCamera, deltaTimeMs);

	if (InputManager::Get().IsKeyDown(EngineKey::T))
	{
		m_CarBody.SetTranslation(0, 0, 1 * deltaTimeMs);
	}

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
