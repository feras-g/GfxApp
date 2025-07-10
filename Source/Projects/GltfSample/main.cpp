#include <Core/App/BaseSampleApp.h>

#include <Core/Graphics/Gltf.hpp>
#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/Renderers/ForwardRenderer.hpp>
#include <Core/Graphics/Renderers/DebugLineRenderer.hpp>

#include <Core/Graphics/CommonRendererResources.hpp>
#include <Core/Graphics/Intersection.hpp>
#include <Core/Util/Timer.h>

class GltfSample : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void Update(float deltaTimeMs, float timeMs) override;
	void Render() override;
	void OnWindowSizeChanged(uint32_t width, uint32_t height) override;
	void OnMouseMove(uint32_t x, uint32_t y) override;
	void OnLeftMouseButtonDown(uint32_t x, uint32_t y) override;
	void cleanup() override;

	void uiShaderEditor();

	void displayUI();

protected:
	GLTFImporter m_Scene;
	GLTFImporter m_Grid;

	Sampler m_LinearSampler;

	ForwardRenderer m_ForwardRenderer;

	DescriptorSetLayout m_FrameDescriptorSetLayout;

	/* True if the renderer scene is shown inside a UI viewport window, instead of swapchain */
	bool m_bShowSceneInViewport = true;
};

void GltfSample::sampleInit()
{
	printf("Initializing GltfSample\n");

	RenderBackend& renderBackend = m_pEngine->GetRenderBackendRef();
	Window& window = m_pEngine->getWindowRef();

	struct ModelDesc
	{
		const char* path;
		SceneLoadOption loadOption;
	};

	ModelDesc modelPath[]
	{
		{ "test/mousePicking/mousePickingTest.glb",  SceneLoadOption::LOAD_OPTION_NONE },
		{ "test/mousePicking/shapes.glb",  SceneLoadOption::LOAD_OPTION_NONE },
		{ "sponza-gltf-pbr/sponza.glb",  SceneLoadOption::LOAD_OPTION_NONE },
		{ "sphere/sphere.gltf",  SceneLoadOption::LOAD_OPTION_NONE },
		{ "bistro/glb/bistro.glb",  SceneLoadOption::LOAD_OPTION_NONE },
		{ "test/animation/simple_vertex_skinning.gltf",  SceneLoadOption::LOAD_OPTION_NONE },
		{ "test/animation/simple_animation.gltf",  SceneLoadOption::LOAD_OPTION_NONE },
		{ "CesiumMan/CesiumMan.gltf",  SceneLoadOption::LOAD_OPTION_NONE },
		{ "test/animation/mixamo/racer/racer.gltf",  SceneLoadOption::LOAD_OPTION_NONE },
		{ "grid/grid.gltf",  SceneLoadOption::LOAD_OPTION_NONE },
		{ "buster_drone/scene.gltf",  SceneLoadOption::LOAD_OPTION_NONE },
		{ "countach/scene.gltf",  SceneLoadOption::LOAD_OPTION_NONE },
	};

	enum modelNames
	{
		TEST_MOUSE_PICKING,
		TEST_MOUSE_PICKING_V2,
		SPONZA,
		SPHERE,
		BISTRO,
		SIMPLE_VERTEX_SKINNING,
		SIMPLE_ANIMATION,
		CESIUM_MAN,
		MIXAMO_RACER,
		GRID,
		BUSTER_DRONE,
		COUNTACH,
		PORSCHE,
	};

	m_Scene.LoadModelFromFile(renderBackend, modelPath[SPONZA].path, modelPath[SPONZA].loadOption);
	m_Grid.LoadModelFromFile(renderBackend, modelPath[GRID].path, modelPath[GRID].loadOption);

	m_ForwardRenderer.Init(renderBackend, m_CommonRenderResources, GLTFImporter::s_StaticMeshDescriptorSetLayout, GLTFImporter::s_SkinnedMeshDescriptorSetLayout, { Mesh::pushConstantRange });

	if (not m_bShowSceneInViewport)
	{
		float aspectRatio = renderBackend.swapchain->desc.width / renderBackend.swapchain->desc.height;
		m_UserCamera.SetAspectRatio(aspectRatio);
	}
}

void GltfSample::Update(float deltaTimeMs, float timeMs)
{
	BaseSampleApp::Update(deltaTimeMs, timeMs);
	m_Scene.update();
	displayUI();
	m_CommonRenderResources.updateFrameData(deltaTimeMs);
}

void GltfSample::Render()
{
	static RenderBackend& renderBackend = m_pEngine->GetRenderBackendRef();

	CommandBuffer cmdBuffer = renderBackend.BeginFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
	{
		const ViewportDesc viewportDesc{ .width = static_cast<float>(renderBackend.swapchain->desc.width), .height = static_cast<float>(renderBackend.swapchain->desc.height) };
		const Rect scissorDesc{ .width = renderBackend.swapchain->desc.width, .height = renderBackend.swapchain->desc.height };

		DescriptorSet& frameDescriptorSet = m_CommonRenderResources.perFrameData[renderBackend.GetCurrentFrameIndex()].descriptorSet;

		renderBackend.SetPolygonMode(cmdBuffer, PolygonMode::FILL);

		m_ForwardRenderer.beginRenderPass(renderBackend, cmdBuffer);
		{
			m_Scene.drawStaticMeshes(renderBackend, frameDescriptorSet, m_ForwardRenderer.getStaticMeshGraphicsPipeline(), cmdBuffer);
			m_Scene.drawSkinnedMeshes(renderBackend, frameDescriptorSet, m_ForwardRenderer.getSkinnedMeshGraphicsPipeline(), cmdBuffer);
		}
		m_ForwardRenderer.endRenderPass(renderBackend, cmdBuffer);

		/* Swapchain */
		renderBackend.beginRenderPassSwapchain();
		{
			renderBackend.SetViewports(1, &viewportDesc);
			renderBackend.SetScissors(1, &scissorDesc);
			UIManager::Render(cmdBuffer);
		}
		renderBackend.endRenderPass();

	}
	renderBackend.submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}


void GltfSample::displayUI()
{
	uiShaderEditor();
	m_ForwardRenderer.displayUI();
}

void GltfSample::OnWindowSizeChanged(uint32_t width, uint32_t height)
{
	static RenderBackend& renderBackend = m_pEngine->GetRenderBackendRef();

	BaseSampleApp::OnWindowSizeChanged(width, height);

	if (not m_bShowSceneInViewport)
	{
		float aspectRatio = renderBackend.swapchain->desc.width / renderBackend.swapchain->desc.height;
		m_UserCamera.SetAspectRatio(aspectRatio);
	}
}

void GltfSample::OnMouseMove(uint32_t x, uint32_t y)
{
	BaseSampleApp::OnMouseMove(x, y);
}

void mousePick(const Camera& camera, GLTFImporter& scene)
{
	if (not UIManager::WantCapture())
	{
		LOG_TRACE("Clicked : {} {}", InputManager::Get().PosMouseCursorClient().x, InputManager::Get().PosMouseCursorClient().y);

		glm::vec3 mousePosNDC = glm::vec3((UI::viewportMousePos / UI::viewportSize) * 2.0f - 1.0f, 1.0f);
		glm::vec4 mousePosViewSpace = glm::inverse(camera.getProjection()) * glm::vec4(mousePosNDC, 1.0f);
		glm::vec4 targetViewSpace = glm::vec4(mousePosViewSpace.x, mousePosViewSpace.y, -1.0f, 0.0f);
		glm::vec4 targetWorldSpace = glm::normalize(glm::inverse(camera.getView()) * targetViewSpace);

		Ray ray
		{
			.origin = camera.controller.getPosition(),
			.direction = targetWorldSpace,
		};

		float closestTmin = FLT_MAX;
		int closestMeshIdx = -1;
		int closestPrimitiveIdx = -1;

		for (size_t meshIdx = 0; meshIdx < scene.meshNode.size(); meshIdx++)
		{
			GltfMesh& mesh = scene.meshNode[meshIdx];

			for (size_t primIdx = 0; primIdx < mesh.subMeshes.size(); primIdx++)
			{
				const GltfMeshPrimitive& primitive = mesh.subMeshes[primIdx];
				const AABB& aabb = scene.aabbs[primitive.aabbIndex];

				RayBoxIntersectionResult intersect = IntersectionTests::rayAABB(ray, aabb);

				if (intersect.success)
				{
					LOG_INFO("Intersected mesh with id {}: at tmin={}", meshIdx, intersect.tmin);

					if (intersect.tmin < closestTmin && intersect.tmin >= camera.m_Znear)
					{
						closestTmin = intersect.tmin;
						closestMeshIdx = meshIdx;
						closestPrimitiveIdx = primIdx;
					}
				}
			}
		}

		/* Closest object selected */
		if (closestMeshIdx != -1 && closestPrimitiveIdx - 1)
		{
			LOG_TRACE("Mouse pick : Closest tmin = {} (Mesh : {} Primitive : {})", closestTmin, closestMeshIdx, closestPrimitiveIdx);
			GltfMeshPrimitive& prim = scene.meshNode[closestMeshIdx].subMeshes[closestPrimitiveIdx];
			UI::pSelectedNode = &scene.meshNode[closestMeshIdx];
			UI::pSelectedAABB = &scene.aabbs[prim.aabbIndex];
		}
	}
}

void GltfSample::OnLeftMouseButtonDown(uint32_t x, uint32_t y)
{
	BaseSampleApp::OnLeftMouseButtonDown(x, y);
	mousePick(*m_CommonRenderResources.pActiveCamera, m_Scene);
}

void GltfSample::uiShaderEditor()
{
	static std::string path = EngineConfig::getAssetsBasePath() + "/Shaders/Default.vert.hlsl";
	TextEditorUI::Render(path);
}

void GltfSample::cleanup()
{
	UIManager::Cleanup();
}

int main()
{
	GltfSample app;
	app.Init("GltfSample");
	app.runMainLoop();
}
