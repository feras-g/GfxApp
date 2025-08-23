#include <Core/App/BaseSampleApp.h>
#include <Core/Graphics/Gltf.hpp>
#include <Core/SceneGraph/SceneNode.hpp>
#include <Core/UIManager.h>
#include <Core/Graphics/Renderers/ForwardRenderer.hpp>
#include <Core/Graphics/Renderers/FinalOutputRenderer.hpp>
#include <Core/Graphics/LightingManager.hpp>
#include <Core/Graphics/Model.hpp>
#include <Core/Graphics/MeshPrimitive.hpp>
#include <Core/Graphics/CommonRendererResources.hpp>
#include <Core/Graphics/Scene.hpp>

class SceneGraphSample : public BaseSampleApp
{
public:
	void SampleInit() final override;
	void Update(float deltaTimeMs, float timeMs) override;
	void Render() override;
	void Cleanup() override;

	void InitRenderers();
protected:

	Scene m_Scene;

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
		{ "powerplant/powerplant.gltf"},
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
		POWERPLANT,
	};

	m_Scene.Init(renderBackend);
	//m_Scene.AddModel(renderBackend, modelPath[UNIT_SPHERE]);
	//m_Scene.AddModel(renderBackend, modelPath[GRID]);
	//m_Scene.AddModel(renderBackend, modelPath[TEST_POINT_LIGHT_INTENSITY]);
	m_Scene.AddModel(renderBackend, modelPath[BISTRO]);

	m_Scene.AddDirectionalLight({ 0.8f, 0.8f, 0.8f}, { 0.0f, 1.0f, 0.0f });

	InitRenderers();

	LOG_INFO("Initialized SceneGraphSample");
}

void SceneGraphSample::InitRenderers()
{
	RenderBackend& renderBackend = m_pEngine->GetRenderBackendRef();

	m_ForwardRenderer.Init(renderBackend, m_CommonRenderResources, { MeshPrimitive::pushConstantRange });
	m_FinalOutputRenderer.Init(renderBackend, m_CommonRenderResources);
}

void SceneGraphSample::Update(float deltaTimeMs, float timeMs)
{
	BaseSampleApp::Update(deltaTimeMs, timeMs);

	UI::ShowMainMenuBar();
	UI::ShowSceneHierarchy(m_Scene);
	UI::ShowSceneLightingManager(m_Scene);
	UI::ShowShaderEditor();
	UI::ShowGizmo(*m_CommonRenderResources.pActiveCamera);

	m_CommonRenderResources.pActiveCamera->ShowSettingsUI();

	CPUTimer::Start("m_Scene.Update");
	m_Scene.Update(deltaTimeMs);
	CPUTimer::Stop("m_Scene.Update");

	UI::ShowTimeSamplesPlot(CPUTimer::GetTimeSamples("m_Scene.Update"));
	UI::ShowTimeSamplesPlot(CPUTimer::GetTimeSamples("m_Scene.Draw"));
	UI::ShowTimeSamplesPlot(CPUTimer::GetTimeSamples("Scene::Update::Animate"));
	UI::ShowTimeSamplesPlot(CPUTimer::GetTimeSamples("Scene::Update m_RootNode->Update"));
	UI::ShowTimeSamplesPlot(CPUTimer::GetTimeSamples("Scene::Update::m_LightingManager->Update()"));
}

void SceneGraphSample::Render()
{
	RenderBackend& renderBackend = m_pEngine->GetRenderBackendRef();
	CommandBuffer cmdBuffer = renderBackend.BeginFrameCommandBuffer(QueueFamily::QF_GRAPHICS);

	const ViewportDesc viewportDesc{ .width = static_cast<float>(renderBackend.swapchain->desc.width), .height = static_cast<float>(renderBackend.swapchain->desc.height) };
	const Rect scissorDesc{ .width = renderBackend.swapchain->desc.width, .height = renderBackend.swapchain->desc.height };
	DescriptorSet& frameDescriptorSet = m_CommonRenderResources.perFrameData[renderBackend.GetCurrentFrameIndex()].descriptorSet;

	{
		m_ForwardRenderer.beginRenderPass(renderBackend, cmdBuffer);
		CPUTimer::Start("m_Scene.Draw");
		m_Scene.Draw(renderBackend, cmdBuffer, frameDescriptorSet, m_ForwardRenderer);
		CPUTimer::Stop("m_Scene.Draw");
		m_ForwardRenderer.endRenderPass(renderBackend, cmdBuffer);
	}

	{
		renderBackend.BeginRenderPassSwapchain();
		m_FinalOutputRenderer.Render(renderBackend, cmdBuffer);
		UIManager::Render(cmdBuffer);
		renderBackend.endRenderPass();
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
	app.Run();
}
