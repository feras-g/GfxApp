#include <Core/App/BaseSampleApp.h>
#include <Core/Graphics/Gltf.hpp>
#include <Core/SceneGraph/SceneNode.hpp>
#include <Core/UIManager.h>
#include <Core/Graphics/Renderers/ForwardRenderer.hpp>
#include <Core/Graphics/Renderers/FinalOutputRenderer.hpp>
#include <Core/Graphics/LightingManager.hpp>

class SceneGraphSample : public BaseSampleApp
{
public:
	void SampleInit() final override;
	void Update(float deltaTimeMs, float timeMs) override;
	void Render() override;
	void Cleanup() override;

	void InitRenderers();
protected:
	std::shared_ptr<SceneNode> m_World;
	std::shared_ptr<SceneNode> m_Node;

	std::vector<Model> m_Models;

	ForwardRenderer m_ForwardRenderer;
	FinalOutputRenderer m_FinalOutputRenderer;
};

void SceneGraphSample::SampleInit()
{
	RenderBackend& renderBackend = m_pEngine->GetRenderBackendRef();

	const char* modelPath[]
	{
		{ "test/mousePicking/mousePickingTest.glb"},
		{ "test/mousePicking/shapes.glb"},
		{ "sponza-gltf-pbr/sponza.glb"},
		{ "sphere/sphere.gltf"},
		{ "bistro/glb/bistro.glb"},
		{ "test/animation/simple_vertex_skinning.gltf"},
		{ "test/animation/simple_animation.gltf"},
		{ "CesiumMan/CesiumMan.gltf"},
		{ "test/animation/mixamo/racer/racer.gltf"},
		{ "grid/grid.gltf"},
		{ "buster_drone/scene.gltf"},
		{ "countach/scene.gltf"},
		{ "porsche/scene.glb"},
		{ "test/hierarchy/testParentChild.glb"},
		{ "VirtualCity/glTF/VirtualCity.gltf"},
		{ "debug_meshes/spotlight_cone.glb"},
		{ "debug_meshes/unit_sphere.glb"},
		{ "test/lighting/PointLightIntensityTest.glb"},
		{ "test/nodes/OrientationTest.glb"},
	};

	enum modelNames
	{
		TEST_MOUSE_PICKING,
		TEST_MOUSE_PICKING_V2,
		SPONZA,
		UNIT_SPHERE,
		BISTRO,
		SIMPLE_VERTEX_SKINNING,
		SIMPLE_ANIMATION,
		CESIUM_MAN,
		MIXAMO_RACER,
		GRID,
		BUSTER_DRONE,
		COUNTACH,
		PORSCHE,
		TEST_HIERARCHY_PARENT_CHILD,
		VIRTUAL_CITY,
		DEBUG_MESH_CONE,
		DEBUG_MESH_SPHERE,
		TEST_POINT_LIGHT_INTENSITY,
		TEST_NODE_ORIENTATION,
	};

	m_Models.push_back(Model());
	m_Models.back().LoadFromFile(renderBackend, modelPath[TEST_MOUSE_PICKING_V2]);

	InitRenderers();

	LOG_INFO("Initialized SceneGraphSample");
}

void SceneGraphSample::InitRenderers()
{
	RenderBackend& renderBackend = m_pEngine->GetRenderBackendRef();

	m_ForwardRenderer.Init(renderBackend, m_CommonRenderResources, { Primitive::pushConstantRange });
	m_FinalOutputRenderer.Init(renderBackend, m_CommonRenderResources);
}

void SceneGraphSample::Update(float deltaTimeMs, float timeMs)
{
	BaseSampleApp::Update(deltaTimeMs, timeMs);
	static Sampler clampLinearSampler = m_pEngine->GetRenderBackendRef().GetOrCreateSampler(SamplerType::CLAMP_LINEAR);

	m_CommonRenderResources.pActiveCamera->Update();
	m_CommonRenderResources.updateFrameData(deltaTimeMs);

	for (Model& model : m_Models)
	{
		for (std::shared_ptr<SceneNode> node : model.GetRootNodes())
		{
			UI::ShowSceneHierarchy(node);
			node->Update(timeMs);
		}
		UI::ShowLightingManagerPanel(model.GetLigthtingManager(), model.GetRootNodes());
		model.GetLigthtingManager().Update();
	}

	UI::ShowSelectedNodeProperties();

	UI::ShowShaderEditor();
	UI::ShowGizmo(*m_CommonRenderResources.pActiveCamera);
	m_CommonRenderResources.pActiveCamera->ShowSettingsUI();
}

void SceneGraphSample::Render()
{
	RenderBackend& renderBackend = m_pEngine->GetRenderBackendRef();
	CommandBuffer cmdBuffer = renderBackend.BeginFrameCommandBuffer(QueueFamily::QF_GRAPHICS);

	{
		const ViewportDesc viewportDesc{ .width = static_cast<float>(renderBackend.swapchain->desc.width), .height = static_cast<float>(renderBackend.swapchain->desc.height) };
		const Rect scissorDesc{ .width = renderBackend.swapchain->desc.width, .height = renderBackend.swapchain->desc.height };
		DescriptorSet& frameDescriptorSet = m_CommonRenderResources.perFrameData[renderBackend.GetCurrentFrameIndex()].descriptorSet;

		{
			m_ForwardRenderer.beginRenderPass(renderBackend, cmdBuffer);

			const GraphicsPipeline& staticMeshGraphicsPipeline = m_ForwardRenderer.getStaticMeshGraphicsPipeline();
			renderBackend.BindPipeline(cmdBuffer, staticMeshGraphicsPipeline);
			renderBackend.BindDescriptorSet(cmdBuffer, 0, staticMeshGraphicsPipeline, frameDescriptorSet);

			for (Model& model : m_Models)
			{
				renderBackend.BindDescriptorSet(cmdBuffer, 2, staticMeshGraphicsPipeline, model.GetLigthtingManager().GetDescriptorSet());

				for (std::shared_ptr<SceneNode>& node : model.GetRootNodes())
				{
					if (node->m_Mesh && node->m_Light)
					{
						renderBackend.SetPolygonMode(cmdBuffer, PolygonMode::LINE);
					}
					else
					{
						renderBackend.SetPolygonMode(cmdBuffer, PolygonMode::FILL);
					}
					node->Draw(renderBackend, cmdBuffer, staticMeshGraphicsPipeline);
				}
			}
			m_ForwardRenderer.endRenderPass(renderBackend, cmdBuffer);
		}

		{
			renderBackend.beginRenderPassSwapchain();
			m_FinalOutputRenderer.Render(renderBackend, cmdBuffer);
			UIManager::Render(cmdBuffer);
			renderBackend.endRenderPass();
		}
	}

	renderBackend.submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void SceneGraphSample::Cleanup()
{
	m_pRenderBackend->WaitIdleGPU();
	BaseSampleApp::Cleanup();
}

int main()
{
	SceneGraphSample app;
	app.Init("SceneGraphSample");
	app.runMainLoop();
}
