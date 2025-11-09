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
	void SampleRender() final override;
	void SampleCleanup() final override;

	virtual void SampleOnWindowResize(uint32_t width, uint32_t height) final override;
	virtual void SampleOnLeftMouseButtonDown(uint32_t x, uint32_t y) final override;
	virtual void SampleOnMiddleMouseButtonDown(uint32_t x, uint32_t y) final override;
	virtual void SampleOnRightMouseButtonDown(uint32_t x, uint32_t y) final override;
	virtual void SampleOnMouseMove(uint32_t x, uint32_t y) final override;
	virtual void SampleOnMouseWheel(int zDelta) final override;
protected:

	Scene m_Scene;
	ForwardRenderer m_ForwardRenderer;
	FinalOutputRenderer m_FinalOutputRenderer;
};

void SceneGraphSample::SampleInit()
{
	/* Init renderers */
	RenderBackend& renderBackend = m_pEngine->GetRenderBackendRef();
	m_ForwardRenderer.Init(renderBackend, m_CommonRenderResources, { MeshPrimitive::pushConstantRange });
	m_FinalOutputRenderer.Init(renderBackend, m_CommonRenderResources);

	/* Init scene */
	std::map<const char*, const char*> models
	{
		{ "Sponza",  { "sponza-gltf-pbr/sponza.glb"} },
		{ "CesiumMan", { "CesiumMan/CesiumMan.glb"} },
		{ "Stormtrooper", { "Stormtrooper/stormtrooper.glb"} },
	};

	m_Scene.Init(renderBackend);
	m_Scene.AddModel(renderBackend, models["Sponza"]);
	//m_Scene.AddModel(renderBackend, models["Stormtrooper"]);

	m_Scene.AddDirectionalLight({ 0.8f, 0.8f, 0.8f }, { 0.0f, 1.0f, 0.0f });
	m_Scene.AddPointLight({ -1.0f, 0.5f, 0.0f }, { 0.0f, 1.0f, 0.0f }, 1.0f);
	m_Scene.AddPointLight({ -1.0f, 0.5f, 1.0f }, { 1.0f, 1.0f, 0.0f }, 1.0f);
	m_Scene.AddPointLight({ 1.0f, 0.5f, 0.0f }, { 0.0f, 1.0f, 1.0f }, 2.0f);

	m_Scene.AddSpotLight({ 0.0f, 0.8f, 0.0f }, { 1.0f, 0.0f, 0.0f }, {-0.5f, 1.0f, 0.0f},  0.5f, 0.6f);
	m_Scene.AddSpotLight({ 0.0f, 0.8f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.5f, 1.0f, 0.0f},  0.5f, 0.6f);
	m_Scene.AddSpotLight({ 0.0f, 0.8f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.5f},  0.5f, 0.6f);
	m_Scene.AddSpotLight({ 0.0f, 0.8f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 0.0f, 1.0f, -0.5f},  0.5f, 0.6f);


	LOG_INFO("Initialized SceneGraphSample");
}

void SceneGraphSample::SampleUpdate(float deltaTimeMs, float timeMs)
{
	UI::ShowMainMenuBar(m_Scene);
	UI::ShowSceneInspectorPanel(m_Scene);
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

void SceneGraphSample::SampleOnWindowResize(uint32_t width, uint32_t height)
{
	UNUSED_PARAMETER(width);
	UNUSED_PARAMETER(height);
}

void SceneGraphSample::SampleOnLeftMouseButtonDown(uint32_t x, uint32_t y)
{
	UNUSED_PARAMETER(x);
	UNUSED_PARAMETER(y);
}

void SceneGraphSample::SampleOnMiddleMouseButtonDown(uint32_t x, uint32_t y)
{
	UNUSED_PARAMETER(x);
	UNUSED_PARAMETER(y);
}

void SceneGraphSample::SampleOnRightMouseButtonDown(uint32_t x, uint32_t y)
{
	UNUSED_PARAMETER(x);
	UNUSED_PARAMETER(y);
}

void SceneGraphSample::SampleOnMouseMove(uint32_t x, uint32_t y)
{
	UNUSED_PARAMETER(x);
	UNUSED_PARAMETER(y);
}

void SceneGraphSample::SampleOnMouseWheel(int zDelta)
{
	UNUSED_PARAMETER(zDelta);
}

int main()
{
	SceneGraphSample app;
	app.Init("SceneGraphSample");
	app.Run();
}
