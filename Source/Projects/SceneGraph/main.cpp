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
	void SampleUpdate(float deltaTimeMs, float timeMs) final override;
	void SampleRender() override;
	void SampleCleanup() override;

	void InitScene();
	void InitRenderers();
protected:

	Scene m_Scene;
	ForwardRenderer m_ForwardRenderer;
	FinalOutputRenderer m_FinalOutputRenderer;
};

void SceneGraphSample::SampleInit()
{
	InitScene();
	InitRenderers();
	LOG_INFO("Initialized SceneGraphSample");
}

void SceneGraphSample::InitScene()
{
	RenderBackend& renderBackend = m_pEngine->GetRenderBackendRef();

	std::map<const char*, const char*> models
	{
		{ "Sponza",  { "sponza-gltf-pbr/sponza.glb"} },
		{ "Bistro",  { "bistro/glb/bistro.glb"} },
		{ "Powerplant", { "powerplant/powerplant.gltf"} },
		{ "CesiumMan", { "CesiumMan/CesiumMan.glb"} },
		{ "[ANIM_TEST] Animation Simple Vertex Skinning", { "test/animation/simple_vertex_skinning.gltf"} },
		{ "[ANIM_TEST] Animation Simple Animation Keyframes", { "test/animation/simple_animation.gltf"} },
		{ "[ANIM_TEST] BoxAnimated", { "test/animation/BoxAnimated.glb"}}, /* https://github.com/KhronosGroup/glTF-Sample-Assets/blob/main/Models/BoxAnimated/README.md */
		{ "BrainStem", { "test/animation/BrainStem.glb"} },
		{ "Banana", { "basic_geometry/banana.glb"} },
		{ "Porsche", { "porsche/scene.glb"} },
		{ "Grid", { "grid/grid.gltf"} }
	};

	m_Scene.Init(renderBackend);
	m_Scene.AddModel(renderBackend, models["[ANIM_TEST] Animation Simple Vertex Skinning"]);
	m_Scene.AddModel(renderBackend, models["Grid"]);

	m_Scene.AddDirectionalLight({ 0.8f, 0.8f, 0.8f }, { 0.0f, 1.0f, 0.0f });
}

void SceneGraphSample::InitRenderers()
{
	RenderBackend& renderBackend = m_pEngine->GetRenderBackendRef();

	m_ForwardRenderer.Init(renderBackend, m_CommonRenderResources, { MeshPrimitive::pushConstantRange });
	m_FinalOutputRenderer.Init(renderBackend, m_CommonRenderResources);
}

void SceneGraphSample::SampleUpdate(float deltaTimeMs, float timeMs)
{
	UI::ShowMainMenuBar();
	UI::ShowScenePanel(m_Scene);
	UI::ShowShaderEditor();
	UI::ShowGizmo(*m_CommonRenderResources.pActiveCamera);
	UI::ShowTimeSamplesPlot(CPUTimer::GetTimerStatsArray());

	m_CommonRenderResources.pActiveCamera->ShowSettingsUI();

	m_Scene.Update(deltaTimeMs);
}

void SceneGraphSample::SampleRender()
{
	RenderBackend& renderBackend = m_pEngine->GetRenderBackendRef();
	CommandBuffer cmdBuffer = renderBackend.BeginFrameCommandBuffer(QueueFamily::QF_GRAPHICS);

	const ViewportDesc viewportDesc{ .width = static_cast<float>(renderBackend.swapchain->desc.width), .height = static_cast<float>(renderBackend.swapchain->desc.height) };
	const Rect scissorDesc{ .width = renderBackend.swapchain->desc.width, .height = renderBackend.swapchain->desc.height };
	DescriptorSet& frameDescriptorSet = m_CommonRenderResources.perFrameData[renderBackend.GetCurrentFrameIndex()].descriptorSet;

	/* Rendering to offscreen images */
	m_ForwardRenderer.BeginRenderPass(renderBackend, cmdBuffer);
	m_Scene.Draw(renderBackend, cmdBuffer, frameDescriptorSet, m_ForwardRenderer);
	m_ForwardRenderer.EndRenderPass(renderBackend, cmdBuffer);

	/* Rendering to swapchain */
	renderBackend.BeginRenderPassSwapchain();
	m_FinalOutputRenderer.Render(renderBackend, cmdBuffer);
	UIManager::Render(cmdBuffer);
	renderBackend.endRenderPass();

	renderBackend.submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void SceneGraphSample::SampleCleanup()
{
	m_pRenderBackend->WaitIdleGPU();
}

int main()
{
	SceneGraphSample app;
	app.Init("SceneGraphSample");
	app.Run();
}
