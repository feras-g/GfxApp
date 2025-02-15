#include <Core/App/BaseSampleApp.h>
#include <Core/EngineImGui.h>

#include <Core/Graphics/Gltf.hpp>
#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/Renderers/ForwardRenderer.hpp>
#include <Core/Graphics/Renderers/DebugMeshes.hpp>
#include <Core/Util/Utils.h>

#include <Core/Graphics/CommonRendererResources.hpp>
#include <Core/Graphics/Renderers/FullscreenPass.h>
#include <Core/Graphics/Intersection.hpp>
#include <Core/Util/Timer.h>


/*
	TODO : 
		- Add UI button to enable the camera following the movement of a character
*/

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

	void UI_ShaderEditor();
	void UI_CameraControls();

	void displayUI();

protected:
	Scene m_Scene;

	CommonRenderResources m_CommonRenderResources;
	ForwardRenderer m_ForwardRenderer;

	DescriptorSetLayout m_FrameDescriptorSetLayout;

	FullscreenQuadRenderer m_FullscreenQuad;

	/* True if the renderer scene is shown inside a UI viewport window, instead of swapchain */
	bool m_bShowSceneInViewport = true;

	size_t m_UserCameraFrustumDebugMeshInstanceIndex;
};

void GltfSample::sampleInit()
{
	printf("Initializing GltfSample\n");

	CommonRenderResources::Config config;
	config.width = pRenderBackend->getSwapchainWidth();
	config.height = pRenderBackend->getSwapchainHeight();
	config.colorFormat = pRenderBackend->getSwapchainFormat();
	config.depthFormat = Format::D16_UNORM;

	m_CommonRenderResources.pActiveCamera = &m_UserCamera;
	m_CommonRenderResources.create(*pRenderBackend, config);

	EngineImGui::init(App::pWindow->getHandle(), App::pRenderBackend.get());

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
		{ "bistro/bistro.glb",  SceneLoadOption::LOAD_OPTION_NONE },
		{ "test/animation/simple_vertex_skinning.gltf",  SceneLoadOption::LOAD_OPTION_NONE },
		{ "test/animation/simple_animation.gltf",  SceneLoadOption::LOAD_OPTION_NONE },
		{ "CesiumMan/CesiumMan.gltf",  SceneLoadOption::LOAD_OPTION_NONE },
		{ "test/animation/mixamo/racer/racer.gltf",  SceneLoadOption::LOAD_OPTION_NONE },
		{ "grid/grid.gltf",  SceneLoadOption::LOAD_OPTION_NONE },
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
	};

	m_Scene.createFromFile(*pRenderBackend, modelPath[MIXAMO_RACER].path, modelPath[MIXAMO_RACER].loadOption);

	std::array<DescriptorSetLayout, 3> forwardRendererDescSetLayout = 
	{ 
		m_CommonRenderResources.perFrameDataDescriptorLayout,
		Mesh::getOrCreateDescriptorSetLayout(*pRenderBackend),
		m_Scene.getDescriptorSet().layout,
	};

	std::array<PushConstantRange, 1> forwardRendererPushConstantRanges =
	{
		GltfMeshPrimitive::pushConstantRange
	};

	m_ForwardRenderer.init(*pRenderBackend, m_CommonRenderResources, forwardRendererDescSetLayout, forwardRendererPushConstantRanges);

	std::array<DescriptorSetLayout, 2> debugLineRendererDescSetLayout =
	{
		m_CommonRenderResources.perFrameDataDescriptorLayout,
		Mesh::getOrCreateDescriptorSetLayout(*pRenderBackend),
	};


	DebugLineRenderer::init(*pRenderBackend, debugLineRendererDescSetLayout, m_ForwardRenderer.getColorAttachment(), m_ForwardRenderer.getDepthAttachment());

	/* Add debug mesh for camera frustum */
	m_UserCameraFrustumDebugMeshInstanceIndex = DebugLineRenderer::getMesh(DebugMeshType::NDC_CUBE).addInstance({});

	if (not m_bShowSceneInViewport)
	{
		m_UserCamera.setAspectRatio(pRenderBackend->getSwapchainAspectRatio());
	}

	/* Setup fullscreen quad renderer */
	m_FullscreenQuad.init(*pRenderBackend, m_CommonRenderResources.offscreenColorAttachment, "FullscreenTexture.frag.hlsl", {});
}

void GltfSample::update(float dt)
{
	m_CommonRenderResources.updateFrameData();

	BaseSampleApp::update(dt);
	m_CanMoveCamera = (UI::isViewportHovered);
	EngineImGui::update(dt);
	InputManager& input = InputManager::getInstance();
	m_pActiveCamera->update(m_CanMoveCamera, dt);
	displayUI();

	m_Scene.updateAnimation(*pRenderBackend, 0, Timer::getTime());

}

void GltfSample::render()
{
	RenderBackend& renderBackend = *pRenderBackend;

	CommandBuffer cmdBuffer;
	pRenderBackend->beginFrameCommandBuffer(cmdBuffer, QueueFamily::QF_GRAPHICS);
	{
		const ViewportDesc viewportDesc{ .width = static_cast<float>(pRenderBackend->getSwapchainWidth()), .height = static_cast<float>(pRenderBackend->getSwapchainHeight()) };
		const Rect scissorDesc{ .width = pRenderBackend->getSwapchainWidth(), .height = pRenderBackend->getSwapchainHeight() };

		DescriptorSet& frameDescriptorSet = m_CommonRenderResources.perFrameData[renderBackend.getCurrentFrameIndex()].descriptorSet;

		{
			/* Draw Scene */
			m_ForwardRenderer.bindStaticMeshPipeline(renderBackend, cmdBuffer);
			m_ForwardRenderer.beginRenderPass(renderBackend, cmdBuffer);
			pRenderBackend->setPolygonMode(cmdBuffer, PolygonMode::FILL);
			m_Scene.drawStaticMeshes(renderBackend, frameDescriptorSet, m_ForwardRenderer.getStaticMeshGraphicsPipeline(), cmdBuffer);

			m_ForwardRenderer.bindSkinnedMeshPipeline(renderBackend, cmdBuffer);
			pRenderBackend->setPolygonMode(cmdBuffer, PolygonMode::FILL);
			m_Scene.drawSkinnedMeshes(renderBackend, frameDescriptorSet, m_ForwardRenderer.getStaticMeshGraphicsPipeline(), cmdBuffer);

			/* Draw camera frustum */
			renderBackend.bindPipeline(cmdBuffer, DebugLineRenderer::getGraphicsPipeline());
			renderBackend.setPolygonMode(cmdBuffer, PolygonMode::FILL);
			renderBackend.bindDescriptorSet(cmdBuffer, 0, DebugLineRenderer::getGraphicsPipeline(), frameDescriptorSet);
			renderBackend.bindDescriptorSet(cmdBuffer, 1, DebugLineRenderer::getGraphicsPipeline(), DebugLineRenderer::getMesh(DebugMeshType::NDC_CUBE).getDescriptorSet());
			glm::mat4 T = glm::translate(glm::identity<glm::mat4>(), m_UserCamera.controller.getPosition());
			glm::mat4 R = glm::mat3(glm::inverse(m_UserCamera.getView()));
			glm::mat4 S = glm::inverse(m_UserCamera.getProjection());
			DebugLineRenderer::getMesh(DebugMeshType::NDC_CUBE).updateInstanceData(renderBackend, m_UserCameraFrustumDebugMeshInstanceIndex, MeshInstanceData{ .model = T * R * S });
			DebugLineRenderer::draw(DebugMeshType::NDC_CUBE, glm::identity<glm::mat4>(), glm::vec4(1.0f, 0.0f, 1.0f, 1.0f), renderBackend, cmdBuffer);
		}
		m_ForwardRenderer.endRenderPass(renderBackend, cmdBuffer);

		/* Swapchain */
		pRenderBackend->beginRenderPassSwapchain();
		{
			pRenderBackend->setViewports(1, &viewportDesc);
			pRenderBackend->setScissors(1, &scissorDesc);
			//m_FullscreenQuad.bindPipeline(renderBackend, cmdBuffer);
			//pRenderBackend->setPolygonMode(cmdBuffer, PolygonMode::FILL);
			//m_FullscreenQuad.render(renderBackend, cmdBuffer);
			EngineImGui::render(cmdBuffer);
		}
		pRenderBackend->endRenderPass();

	}
	pRenderBackend->submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void GltfSample::cleanup()
{
	EngineImGui::cleanup();
}

void GltfSample::displayUI()
{
	if (m_bShowSceneInViewport)
	{
		UI::renderSceneViewport(*m_pActiveCamera, m_ForwardRenderer.getColorAttachmentTexture());
	}

	UI_CameraControls();
	UI_ShaderEditor();
	m_ForwardRenderer.displayUI();
}

void GltfSample::onWindowSizeChanged(uint32_t width, uint32_t height)
{
	BaseSampleApp::onWindowSizeChanged(width, height);

	if (not m_bShowSceneInViewport)
	{
		m_UserCamera.setAspectRatio(pRenderBackend->getSwapchainAspectRatio());
	}
}

void GltfSample::onMouseMove(uint32_t x, uint32_t y)
{
	BaseSampleApp::onMouseMove(x, y);
}

void GltfSample::onLeftMouseButtonDown(uint32_t x, uint32_t y)
{
	BaseSampleApp::onLeftMouseButtonDown(x, y);

	/* Mouse picking tests */
	if (UI::canMousePick)
	{
		LOG_INFO("{} {}", InputManager::getInstance().mouse.posCursorClient.x, InputManager::getInstance().mouse.posCursorClient.y);

		glm::vec3 ndcMousePos = glm::vec3((UI::viewportMousePos / UI::viewportSize) * 2.0f - 1.0f, 1.0f);
		glm::vec4 clipMousePos = glm::vec4(ndcMousePos.x, ndcMousePos.y, 1.0f, 1.0f);
		glm::vec4 viewMousePos = glm::inverse(m_pActiveCamera->getProjection()) * glm::vec4(ndcMousePos, 1.0f);
		glm::vec4 rayViewSpace = glm::vec4(viewMousePos.x, viewMousePos.y, -1.0f, 0.0f);
		glm::vec4 rayWorldSpace = glm::inverse(m_pActiveCamera->getView()) * rayViewSpace;
		rayWorldSpace = glm::normalize(rayWorldSpace);

		Ray ray;
		ray.o = m_pActiveCamera->controller.getPosition();
		ray.d = rayWorldSpace;

		bool foundIntersection = false;

		float closestTmin = FLT_MAX;
		int closestMeshIdx = -1;
		int closestPrimitiveIdx = -1;

		for (size_t meshIdx = 0; meshIdx < m_Scene.meshes.size(); meshIdx++)
		{
			GltfMesh& mesh = m_Scene.meshes[meshIdx];

			for (size_t primIdx = 0; primIdx < mesh.primitives.size(); primIdx++)
			{
				const GltfMeshPrimitive& primitive = mesh.primitives[primIdx];
				const AABB& aabb = m_Scene.aabbs[primitive.aabbIndex];

				Ray_AABB_IntersectionResult primHit = IntersectionTests::rayAABB(ray, aabb);

				if (primHit.isIntersecting)
				{
					LOG_INFO("tmin list : {}", primHit.tmin);

					if (primHit.tmin < closestTmin
						&& primHit.tmin >= 0.0f)
					{
						closestTmin = primHit.tmin;
						closestMeshIdx = meshIdx;
						closestPrimitiveIdx = primIdx;
					}

				}
			}
		}

		/* Closest object selected */
		if (closestMeshIdx != -1 && closestPrimitiveIdx - 1)
		{
			LOG_TRACE("closest tmin = {} (Mesh : {} Primitive : {})", closestTmin, closestMeshIdx, closestPrimitiveIdx);
			GltfMeshPrimitive& prim = m_Scene.meshes[closestMeshIdx].primitives[closestPrimitiveIdx];
			UI::pLastSelectedPrimitiveNode = &m_Scene.meshes[closestMeshIdx].primitives[closestPrimitiveIdx];
			UI::pLastSelectedPrimitiveAABB = &m_Scene.aabbs[prim.aabbIndex];
		}
	}
}

void GltfSample::UI_ShaderEditor()
{
	static std::string path = GenericUtils::getWorkingDirectoryPath() + "/Assets/Shaders/Default.vert.hlsl";
	TextEditorUI::render(path);
}

void GltfSample::UI_CameraControls()
{
	EngineImGui::beginWindow("Camera Controls");
	if (EngineImGui::button("Viewport Top View"))
	{
		m_EditorCamera.controller.setRadius(50);
		m_EditorCamera.controller.setPolarAngle(glm::radians(M_PI_OVER_2));
		m_EditorCamera.controller.setAzimuthAngle(glm::radians(0.0f));
		m_pActiveCamera = &m_EditorCamera;
	}
	if (EngineImGui::button("Viewport Bottom View"))
	{
		m_EditorCamera.controller.setRadius(50);
		m_EditorCamera.controller.setPolarAngle(glm::radians(-M_PI_OVER_2));
		m_EditorCamera.controller.setAzimuthAngle(glm::radians(0.0f));
		m_pActiveCamera = &m_EditorCamera;
	}

	if (EngineImGui::button("Viewport Left View"))
	{
		m_EditorCamera.controller.setRadius(50);
		m_EditorCamera.controller.setPolarAngle(glm::radians(0.0f));
		m_EditorCamera.controller.setAzimuthAngle(glm::radians(-M_PI_OVER_2));
		m_pActiveCamera = &m_EditorCamera;
	}
	if (EngineImGui::button("Viewport Right View"))
	{
		m_EditorCamera.controller.setRadius(50);
		m_EditorCamera.controller.setPolarAngle(glm::radians(0.0f));
		m_EditorCamera.controller.setAzimuthAngle(glm::radians(M_PI_OVER_2));
		m_pActiveCamera = &m_EditorCamera;
	}

	if (EngineImGui::button("Player Camera"))
	{
		m_pActiveCamera = &m_UserCamera;
	}
	
	m_UserCamera.displayUI();

	EngineImGui::endWindow();
}

int main()
{
	GltfSample app;
	app.init("GltfSample");
	app.runMainLoop();
}
