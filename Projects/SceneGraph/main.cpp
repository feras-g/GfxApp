#include "App/BaseSampleApp.h"
#include "Graphics/Renderer/ForwardRenderer.hpp"
#include "Graphics/Renderer/BlitRenderer.hpp"
#include "Graphics/MeshPrimitive.hpp"
#include "Graphics/Frame.hpp"
#include "Scene/Scene.hpp"
#include "UI/UIManager.h"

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
	BlitRenderer m_BlitRenderer;
};

void SceneGraphSample::SampleInit()
{
	/* Init renderers */
	RenderBackend& renderBackend = m_pEngine->GetRenderBackendRef();
	m_ForwardRenderer.Init(renderBackend, m_Frames, { MeshPrimitive::pushConstantRange });
	m_BlitRenderer.Init(renderBackend, m_Frames);

	/* Init scene */
	std::map<const char*, const char*> models
	{
		{ "Sponza",  { "Assets/Models/sponza-gltf-pbr/sponza.glb"} },
		{ "CesiumMan", { "Assets/Models/CesiumMan/CesiumMan.glb"} },
	};

	m_Scene.Init(renderBackend);
	m_Scene.LoadModel(renderBackend, { "Assets/Models/sponza-gltf-pbr/sponza.glb" });
	m_Scene.LoadModel(renderBackend, { "Assets/Models/CesiumMan/CesiumMan.glb" });

	/* Lights store their direction as a quaternion with w = 0, i.e. a 180 degrees rotation around that axis, applied to the default
	 * direction +Y. Passing the half vector between +Y and the wanted direction gives the wanted direction after rotation. */
	auto toLight = [](glm::vec3 direction) { return glm::normalize(glm::normalize(direction) + glm::vec3(0.0f, 1.0f, 0.0f)); };

	/* Warm sun coming from behind the camera, and a cooler sky light to fill the opposite side of the nave */
	m_Scene.AddDirectionalLight({ 2.7f, 2.5f, 2.15f }, toLight({ 0.6f, 0.7f, 0.5f }));
	m_Scene.AddDirectionalLight({ 1.8f, 2.0f, 2.4f }, toLight({ 0.5f, 0.5f, -0.8f }));

	m_Scene.AddPointLight({ -1.0f, 0.5f, 1.0f }, { 1.0f, 1.0f, 0.0f }, 1.0f);
	m_Scene.AddPointLight({ -2.5f, 2.6f, 0.0f }, { 16.0f, 14.5f, 12.5f }, 15.0f);

	m_Scene.AddSpotLight({ 0.0f, 2.5f, 0.0f }, { 9.0f, 0.6f, 0.3f }, {-0.5f, 1.0f, 0.0f},  0.5f, 0.6f);
	m_Scene.AddSpotLight({ 0.0f, 2.5f, 0.0f }, { 0.3f, 5.0f, 1.0f }, { 0.5f, 1.0f, 0.0f},  0.5f, 0.6f);
	m_Scene.AddSpotLight({ 0.0f, 2.5f, 0.0f }, { 0.4f, 1.8f, 13.0f }, { 0.0f, 1.0f, 0.5f},  0.5f, 0.6f);
	m_Scene.AddSpotLight({ 0.0f, 0.8f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 0.0f, 1.0f, -0.5f},  0.5f, 0.6f);

	/* Place the character closer to the camera, turned slightly towards it */
	for (std::shared_ptr<SceneNode>& node : m_Scene.GetRootNode()->GetChildren())
	{
		if (node->GetName() == "Z_UP") /* Root node of CesiumMan */
		{
			const glm::quat rotation(node->m_Rotation.w, node->m_Rotation.x, node->m_Rotation.y, node->m_Rotation.z);
			const glm::quat turned = glm::angleAxis(glm::radians(35.0f), glm::vec3(0.0f, 1.0f, 0.0f)) * rotation;
			node->SetLocalRotation({ turned.x, turned.y, turned.z, turned.w });
			node->SetLocalTranslation({ 0.5f, 0.0f, 0.0f });
			UI::pSelectedNode = node; /* Show its gizmo at startup */
		}
	}

	/* Look down the nave */
	if (OrbitCameraController* orbit = dynamic_cast<OrbitCameraController*>(&m_pActiveCamera->GetCurrentCameraController()))
	{
		orbit->SetTarget({ 0.0f, 0.8f, 0.0f });
		orbit->SetRadius(3.2f);
		orbit->SetYaw(0.03f);
		orbit->SetPitch(0.24f);
	}

	LOG_INFO("Initialized SceneGraphSample");
}

void SceneGraphSample::SampleUpdate(float deltaTimeMs, float timeMs)
{
	UI::ShowMainMenuBar(m_Scene);
	UI::ShowSceneInspectorPanel(m_Scene);
	UI::ShowShaderEditor();
	UI::ShowGizmo(*m_pActiveCamera);
	UI::ShowTimeSamplesPlot(CPUTimer::GetTimerStatsArray());

	m_pActiveCamera->ShowSettingsUI();

	m_Scene.Update(deltaTimeMs);
}

void SceneGraphSample::SampleRender()
{
	RenderBackend& renderBackend = m_pEngine->GetRenderBackendRef();
	CommandBuffer cmdBuffer = renderBackend.BeginFrameCommandBuffer(QueueFamily::QF_GRAPHICS);

	const ViewportDesc viewportDesc{ .width = static_cast<float>(renderBackend.swapchain->desc.width), .height = static_cast<float>(renderBackend.swapchain->desc.height) };
	const Rect scissorDesc{ .width = renderBackend.swapchain->desc.width, .height = renderBackend.swapchain->desc.height };
	DescriptorSet& frameDescriptorSet = m_Frames[renderBackend.GetCurrentFrameIndex()].dataDescriptorSet;

	/* Rendering to offscreen images */
	m_ForwardRenderer.BeginRenderPass(renderBackend, cmdBuffer);
	m_Scene.Draw(renderBackend, cmdBuffer, frameDescriptorSet, m_ForwardRenderer);
	m_ForwardRenderer.EndRenderPass(renderBackend, cmdBuffer);

	/* Rendering to swapchain */
	renderBackend.BeginRenderPassSwapchain();
	m_BlitRenderer.Render(renderBackend, cmdBuffer);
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
