#include <Core/App/BaseSampleApp.h>
#include <Core/EngineImGui.h>

#include <Core/Graphics/Gltf.hpp>
#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/Renderers/ForwardRenderer.hpp>
#include <Core/Graphics/Renderers/DebugLineRenderer.hpp>

#include <Core/Graphics/CommonRendererResources.hpp>
#include <Core/Graphics/Renderers/FullscreenPass.h>
#include <Core/Graphics/Intersection.hpp>
#include <Core/Util/Timer.h>

class GltfSample : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void update(float dt) override;
	void render() override;
	void onWindowSizeChanged(uint32_t width, uint32_t height) override;
	void onMouseMove(uint32_t x, uint32_t y) override;
	void onLeftMouseButtonDown(uint32_t x, uint32_t y) override;
	void cleanup() override;

	void uiShaderEditor();
	void uiCameraEditor();
	void uiSceneViewport();

	void displayUI();

protected:
	Scene m_Scene;
	Scene m_Grid;

	Sampler m_LinearSampler;

	ForwardRenderer m_ForwardRenderer;

	DescriptorSetLayout m_FrameDescriptorSetLayout;

	FullscreenQuadRenderer m_FullscreenQuad;

	/* True if the renderer scene is shown inside a UI viewport window, instead of swapchain */
	bool m_bShowSceneInViewport = true;
};

void GltfSample::sampleInit()
{
	printf("Initializing GltfSample\n");

	RenderBackend& renderBackend = m_pEngine->getRenderBackendRef();
	Window& window = m_pEngine->getWindowRef();

	CommonRenderResources::Config config;
	config.width = renderBackend.swapchain->desc.width;
	config.height = renderBackend.swapchain->desc.height;
	config.offscreenColorAttachmentFormat = renderBackend.swapchain->desc.format;
	config.offscreenDepthAttachmentFormat = Format::D16_UNORM;
	config.pActiveCamera = &m_UserCamera;
	m_CommonRenderResources.create(renderBackend, config);

	EngineImGui::init(window.getHandle(), renderBackend);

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
	};

	m_Scene.createFromFile(renderBackend, modelPath[BISTRO].path, modelPath[BISTRO].loadOption);
	m_Grid.createFromFile(renderBackend, modelPath[GRID].path, modelPath[GRID].loadOption);

	std::array<DescriptorSetLayout, 3> forwardRendererDescSetLayout =
	{
		m_CommonRenderResources.perFrameDataDescriptorLayout,
		Mesh::getOrCreateDescriptorSetLayout(renderBackend),
		m_Scene.descriptorSet.layout,
	};

	std::array<PushConstantRange, 1> forwardRendererPushConstantRanges =
	{
		GltfMeshPrimitive::pushConstantRange
	};

	m_ForwardRenderer.init(renderBackend, m_CommonRenderResources, forwardRendererDescSetLayout, forwardRendererPushConstantRanges);

	if (not m_bShowSceneInViewport)
	{
		float aspectRatio = renderBackend.swapchain->desc.width / renderBackend.swapchain->desc.height;
		m_UserCamera.setAspectRatio(aspectRatio);
	}

	/* Setup fullscreen quad renderer */
	m_FullscreenQuad.init(renderBackend, m_CommonRenderResources, "TriangleFullscreenTexture.frag.hlsl", {});
}

void GltfSample::update(float dt)
{
	BaseSampleApp::update(dt);
	EngineImGui::update(dt);
	displayUI();

	m_Scene.update();
	m_CanUpdateCamera = UI::isViewportHovered || (m_CommonRenderResources.pActiveCamera == &m_EditorCamera);
	m_CommonRenderResources.pActiveCamera->update(m_CanUpdateCamera, dt);
	m_CommonRenderResources.updateFrameData();
}

void GltfSample::render()
{
	static RenderBackend& renderBackend = m_pEngine->getRenderBackendRef();

	CommandBuffer cmdBuffer = renderBackend.beginFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
	{
		const ViewportDesc viewportDesc{ .width = static_cast<float>(renderBackend.swapchain->desc.width), .height = static_cast<float>(renderBackend.swapchain->desc.height) };
		const Rect scissorDesc{ .width = renderBackend.swapchain->desc.width, .height = renderBackend.swapchain->desc.height };

		DescriptorSet& frameDescriptorSet = m_CommonRenderResources.perFrameData[renderBackend.getCurrentFrameIndex()].descriptorSet;

		m_ForwardRenderer.beginRenderPass(renderBackend, cmdBuffer);
		{
			/* Draw Scene */

			m_ForwardRenderer.bindStaticMeshPipeline(renderBackend, cmdBuffer);
			m_Scene.drawStaticMeshes(renderBackend, frameDescriptorSet, m_ForwardRenderer.getStaticMeshGraphicsPipeline(), cmdBuffer);

			m_ForwardRenderer.bindSkinnedMeshPipeline(renderBackend, cmdBuffer);
			m_Scene.drawSkinnedMeshes(renderBackend, frameDescriptorSet, m_ForwardRenderer.getStaticMeshGraphicsPipeline(), cmdBuffer);
		}
		m_ForwardRenderer.endRenderPass(renderBackend, cmdBuffer);

		/* Swapchain */
		renderBackend.beginRenderPassSwapchain();
		{
			renderBackend.setViewports(1, &viewportDesc);
			renderBackend.setScissors(1, &scissorDesc);
			//m_FullscreenQuad.bindPipeline(renderBackend, cmdBuffer);
			//renderBackend.setPolygonMode(cmdBuffer, PolygonMode::FILL);
			//m_FullscreenQuad.render(renderBackend, cmdBuffer);
			EngineImGui::render(cmdBuffer);
		}
		renderBackend.endRenderPass();

	}
	renderBackend.submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}


void GltfSample::displayUI()
{
	uiSceneViewport();
	uiShaderEditor();
	uiCameraEditor();
	m_ForwardRenderer.displayUI();
}

void GltfSample::onWindowSizeChanged(uint32_t width, uint32_t height)
{
	static RenderBackend& renderBackend = m_pEngine->getRenderBackendRef();

	BaseSampleApp::onWindowSizeChanged(width, height);

	if (not m_bShowSceneInViewport)
	{
		float aspectRatio = renderBackend.swapchain->desc.width / renderBackend.swapchain->desc.height;
		m_UserCamera.setAspectRatio(aspectRatio);
	}
}

void GltfSample::onMouseMove(uint32_t x, uint32_t y)
{
	BaseSampleApp::onMouseMove(x, y);
}

void mousePick(const Camera& camera, Scene& scene)
{
	if (UI::canMousePick)
	{
		LOG_TRACE("Clicked : {} {}", InputManager::getInstance().mouse.posCursorClient.x, InputManager::getInstance().mouse.posCursorClient.y);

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

		for (size_t meshIdx = 0; meshIdx < scene.meshes.size(); meshIdx++)
		{
			GltfMesh& mesh = scene.meshes[meshIdx];

			for (size_t primIdx = 0; primIdx < mesh.primitives.size(); primIdx++)
			{
				const GltfMeshPrimitive& primitive = mesh.primitives[primIdx];
				const AABB& aabb = scene.aabbs[primitive.aabbIndex];

				RayBoxIntersectionResult intersect = IntersectionTests::rayAABB(ray, aabb);

				if (intersect.success)
				{
					LOG_INFO("Intersected mesh with id {}: at tmin={}", meshIdx, intersect.tmin);

					if (intersect.tmin < closestTmin && intersect.tmin >= camera.zNear)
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
			GltfMeshPrimitive& prim = scene.meshes[closestMeshIdx].primitives[closestPrimitiveIdx];
			UI::pLastSelectedPrimitiveNode = &scene.meshes[closestMeshIdx].primitives[closestPrimitiveIdx];
			UI::pLastSelectedPrimitiveAABB = &scene.aabbs[prim.aabbIndex];
		}
	}
}

void GltfSample::onLeftMouseButtonDown(uint32_t x, uint32_t y)
{
	BaseSampleApp::onLeftMouseButtonDown(x, y);
	mousePick(*m_CommonRenderResources.pActiveCamera, m_Scene);
}

void GltfSample::uiShaderEditor()
{
	static std::string path = EngineConfig::get().assetsBasePath + "/Shaders/Default.vert.hlsl";
	TextEditorUI::render(path);
}

void GltfSample::uiCameraEditor()
{
	if (EngineImGui::beginWindow("Camera Controls"))
	{
		if (EngineImGui::button("Viewport Top View"))
		{
			m_EditorCamera.controller.setRadius(50);
			m_EditorCamera.controller.setPolarAngle(glm::radians(M_PI_OVER_2));
			m_EditorCamera.controller.setAzimuthAngle(glm::radians(0.0f));
			m_CommonRenderResources.pActiveCamera = &m_EditorCamera;
		}
		if (EngineImGui::button("Viewport Bottom View"))
		{
			m_EditorCamera.controller.setRadius(50);
			m_EditorCamera.controller.setPolarAngle(glm::radians(-M_PI_OVER_2));
			m_EditorCamera.controller.setAzimuthAngle(glm::radians(0.0f));
			m_CommonRenderResources.pActiveCamera = &m_EditorCamera;
		}

		if (EngineImGui::button("Viewport Left View"))
		{
			m_EditorCamera.controller.setRadius(50);
			m_EditorCamera.controller.setPolarAngle(glm::radians(0.0f));
			m_EditorCamera.controller.setAzimuthAngle(glm::radians(-M_PI_OVER_2));
			m_CommonRenderResources.pActiveCamera = &m_EditorCamera;
		}
		if (EngineImGui::button("Viewport Right View"))
		{
			m_EditorCamera.controller.setRadius(50);
			m_EditorCamera.controller.setPolarAngle(glm::radians(0.0f));
			m_EditorCamera.controller.setAzimuthAngle(glm::radians(M_PI_OVER_2));
			m_CommonRenderResources.pActiveCamera = &m_EditorCamera;
		}

		if (EngineImGui::button("Player Camera"))
		{
			m_CommonRenderResources.pActiveCamera = &m_UserCamera;
		}
	}

	
	m_UserCamera.displayUI();

	EngineImGui::endWindow();
}

void GltfSample::uiSceneViewport()
{
	if (m_bShowSceneInViewport)
	{
		UI::renderSceneViewport(m_Scene, *m_CommonRenderResources.pActiveCamera, m_ForwardRenderer.getColorAttachmentTexture(), m_pEngine->getRenderBackendRef().GetSampler(SamplerType::CLAMP_LINEAR));
	}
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
