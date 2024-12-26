#include <Core/App/BaseSampleApp.h>
#include <Core/EngineImGui.h>

#include <Core/Graphics/Gltf.hpp>
#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/Renderers/ForwardRenderer.hpp>
#include <Core/Graphics/Renderers/DebugMeshes.hpp>
#include <Core/Util/Utils.h>
#include <Core/Graphics/FrameData.hpp>

#include <Core/Graphics/Renderers/RendererCommon.hpp>
#include <Core/Graphics/Renderers/FullscreenPass.h>
#include <Core/Graphics/Intersection.hpp>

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
	Scene m_GltfScene;

	Shader m_VS;
	Shader m_FS;

	RendererCommon m_RendererCommonResources;
	ForwardRenderer m_ForwardRenderer;
	
	std::vector<DescriptorSet> m_FrameDescriptorSet;

	DescriptorSetLayout m_FrameDescriptorSetLayout;

	FullscreenQuadRenderer m_FullscreenQuad;

	std::vector<FrameData> m_FrameData;

	void createFrameData();
	void updateFrameData();

	/* True if the renderer scene is shown inside a UI viewport window, instead of swapchain */
	bool m_bShowSceneInViewport = true;
};

void GltfSample::sampleInit()
{
	EngineImGui::init(App::pWindow->getHandle(), App::pRenderBackend.get());
	printf("Initializing GltfSample\n");

	createFrameData();

	const char* modelPath[]
	{
		"test/mousePicking/mousePickingTest.glb",
		"test/mousePicking/shapes.glb",
		"sponza-gltf-pbr/sponza.glb",
		"sphere/sphere.gltf",
		"bistro/bistro.glb",
	};

	enum modelNames
	{
		TEST_MOUSE_PICKING,
		TEST_MOUSE_PICKING_V2,
		SPONZA,
		SPHERE,
		BISTRO,
	};

	m_GltfScene.createFromFile(*pRenderBackend, modelPath[SPONZA], GLTFLoadOption::LOAD_OPTION_FLIP_Y_COORD);

	/* Create a descriptor set for data constant in a frame */
	for (size_t frameIdx = 0; frameIdx < RenderBackend::NUM_FRAMES_IN_FLIGHT; frameIdx++)
	{
		
		m_FrameDescriptorSet.push_back(DescriptorSet());
		m_FrameDescriptorSet.back().desc.layout.bindings = 
		{
			{ "Descriptor Binding : Camera UBO", 0, 1, DescriptorType::UNIFORM_BUFFER , ShaderStage::SHADER_STAGE_VERTEX, { { m_FrameData[frameIdx].GPUData.uniformBuffer.gfxApiResourceHandle, 0, m_FrameData[frameIdx].GPUData.uniformBuffer.desc.sizeBytes }} }
		};
		pRenderBackend->createDescriptorSet(m_FrameDescriptorSet.back());
	}

	std::array<DescriptorSetLayout, 3> forwardRendererDescSetLayout = 
	{ 
		m_FrameDescriptorSet[0].desc.layout,
		Mesh::getOrCreateDescriptorSetLayout(*pRenderBackend),
		m_GltfScene.getDescriptorSetLayout(),
	};

	std::array<PushConstantRange, 1> forwardRendererPushConstantRanges =
	{
		PrimitiveNode::pushConstantRange
	};

	m_RendererCommonResources.create(*pRenderBackend, pRenderBackend->getSwapchainWidth(), pRenderBackend->getSwapchainHeight(), pRenderBackend->getSwapchainFormat(), Format::D16_UNORM);
	m_ForwardRenderer.init(*pRenderBackend, m_RendererCommonResources, forwardRendererDescSetLayout, forwardRendererPushConstantRanges);


	std::array<DescriptorSetLayout, 2> debugLineRendererDescSetLayout =
	{
		m_FrameDescriptorSet[0].desc.layout,
		Mesh::getOrCreateDescriptorSetLayout(*pRenderBackend),
	};

	DebugLineRenderer::init(*pRenderBackend, debugLineRendererDescSetLayout, m_ForwardRenderer.getColorAttachment(), m_ForwardRenderer.getDepthAttachment());

	if (not m_bShowSceneInViewport)
	{
		m_UserCamera.setAspectRatio(pRenderBackend->getSwapchainAspectRatio());
	}

	/* Render output to full screen quad */
	m_FullscreenQuad.fragmentShader.desc.shaderFilename = "FullscreenTexture.frag.hlsl";
	m_FullscreenQuad.fragmentShader.desc.stage = ShaderStage::SHADER_STAGE_FRAGMENT;
	pRenderBackend->createShader(m_FullscreenQuad.fragmentShader);

	DescriptorSet fullscreenDescriptorSet;
	fullscreenDescriptorSet.desc.layout.bindings.push_back(
		{
			.debugName = "Descriptor Binding : Renderer Common Final render output",
			.bindingNumber = 0,
			.descriptorCount = 1,
			.descriptorType = DescriptorType::COMBINED_IMAGE_SAMPLER,
			.shaderStages = ShaderStage::SHADER_STAGE_FRAGMENT,
			.imageDescriptorData
			{
				{ m_RendererCommonResources.offscreenColorAttachment.texture.gfxApiResourceHandle, ImageLayout::SHADER_READ_ONLY }
			}
		});
	pRenderBackend->createDescriptorSet(fullscreenDescriptorSet);
	m_FullscreenQuad.descriptorSets.push_back(fullscreenDescriptorSet);
	m_FullscreenQuad.init(*pRenderBackend);
}

void GltfSample::displayUI()
{
	if (m_bShowSceneInViewport)
	{
		UI::renderSceneViewport(*m_pCurrentCamera, m_ForwardRenderer.getColorAttachmentTexture());
	}

	UI_CameraControls();
	UI_ShaderEditor();
	m_ForwardRenderer.displayUI();
}

void GltfSample::update(float dt)
{
	m_CanMoveCamera = (UI::isViewportHovered);

	updateFrameData();
	EngineImGui::update(dt);
	BaseSampleApp::update(dt);
	InputManager& input = InputManager::getInstance();
	m_pCurrentCamera->update(m_CanMoveCamera, dt);
	displayUI();
}

void GltfSample::render()
{
	RenderBackend& renderBackend = *pRenderBackend;

	CommandBuffer cmdBuffer;
	pRenderBackend->beginFrameCommandBuffer(cmdBuffer, QueueFamily::QF_GRAPHICS);
	{
		const ViewportDesc viewportDesc{ .width = static_cast<float>(pRenderBackend->getSwapchainWidth()), .height = static_cast<float>(pRenderBackend->getSwapchainHeight()) };
		const Rect scissorDesc{ .width = pRenderBackend->getSwapchainWidth(), .height = pRenderBackend->getSwapchainHeight() };

		DescriptorSet& frameDescriptorSet = m_FrameDescriptorSet[renderBackend.getCurrentFrameIndex()];

		/* Offscreen */
		m_ForwardRenderer.beginRenderPass(renderBackend, cmdBuffer);
		{
			/* Draw Scene */
			m_ForwardRenderer.bindPipeline(renderBackend, cmdBuffer);
			pRenderBackend->setViewports(1, &viewportDesc);
			pRenderBackend->setScissors(1, &scissorDesc);
			pRenderBackend->setPolygonMode(cmdBuffer, PolygonMode::FILL);
			m_GltfScene.draw(renderBackend, frameDescriptorSet, m_ForwardRenderer.getGraphicsPipeline(), cmdBuffer);

			/* Draw camera frustum */
			renderBackend.bindPipeline(cmdBuffer, DebugLineRenderer::getGraphicsPipeline());
			renderBackend.setPolygonMode(cmdBuffer, PolygonMode::FILL);
			renderBackend.bindDescriptorSet(cmdBuffer, 0, DebugLineRenderer::getGraphicsPipeline(), frameDescriptorSet);
			renderBackend.bindDescriptorSet(cmdBuffer, 1, DebugLineRenderer::getGraphicsPipeline(), DebugLineRenderer::getMesh(DebugMeshType::NDC_CUBE).getDescriptorSet());
			glm::mat4 T = glm::translate(glm::identity<glm::mat4>(), m_UserCamera.controller.getPosition());
			glm::mat4 R = glm::mat3(glm::inverse(m_UserCamera.getView()));
			glm::mat4 S = glm::inverse(m_UserCamera.getProjection());
			DebugLineRenderer::draw(DebugMeshType::NDC_CUBE, T * R * S, glm::vec4(1.0f, 0.0f, 1.0f, 1.0f), renderBackend, cmdBuffer);

		}
		m_ForwardRenderer.endRenderPass(renderBackend, cmdBuffer);

		/* Swapchain */
		pRenderBackend->beginRenderPassSwapchain();
		{
			//m_FullscreenQuad.bindPipeline(renderBackend, cmdBuffer);
			//pRenderBackend->setPolygonMode(cmdBuffer, PolygonMode::FILL);
			//m_FullscreenQuad.render(renderBackend, cmdBuffer);
			EngineImGui::render(cmdBuffer);
		}
		pRenderBackend->endRenderPass();

	}
	pRenderBackend->submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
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

static glm::mat4 T;
void GltfSample::onLeftMouseButtonDown(uint32_t x, uint32_t y)
{
	BaseSampleApp::onLeftMouseButtonDown(x, y);

	/* Mouse picking tests */
	if (UI::canMousePick)
	{
		LOG_INFO("{} {}", InputManager::getInstance().mouse.posCursorClient.x, InputManager::getInstance().mouse.posCursorClient.y);
		
		glm::vec3 ndcMousePos = glm::vec3((UI::mousePos / UI::viewportSize) * 2.0f - 1.0f, 1.0f);
		glm::vec4 clipMousePos = glm::vec4(ndcMousePos.x, ndcMousePos.y, 1.0f, 1.0f);
		glm::vec4 viewMousePos = glm::inverse(m_pCurrentCamera->getProjection()) * glm::vec4(ndcMousePos, 1.0f);
		glm::vec4 rayViewSpace = glm::vec4(viewMousePos.x, viewMousePos.y, -1.0f, 0.0f);
		glm::vec4 rayWorldSpace = glm::inverse(m_pCurrentCamera->getView()) * rayViewSpace;
		rayWorldSpace = glm::normalize(rayWorldSpace);


		Ray ray;
		ray.o = m_pCurrentCamera->controller.getPosition();
		ray.d = rayWorldSpace;

		bool foundIntersection = false;

		float closestTmin = FLT_MAX;
		int closestMeshIdx = -1;
		int closestPrimitiveIdx = -1;

		for (size_t meshIdx = 0; meshIdx < m_GltfScene.meshNodes.size(); meshIdx++)
		{
			MeshNode& mesh = m_GltfScene.meshNodes[meshIdx];

			for (size_t primIdx = 0; primIdx < mesh.primitiveNodes.size(); primIdx++)
			{
				const PrimitiveNode& primitive = mesh.primitiveNodes[primIdx];
				const AABB& aabb = m_GltfScene.aabbs[primitive.aabbIndex];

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
			PrimitiveNode& prim = m_GltfScene.meshNodes[closestMeshIdx].primitiveNodes[closestPrimitiveIdx];
			UI::pLastSelectedPrimitive = &m_GltfScene.meshNodes[closestMeshIdx].primitiveNodes[closestPrimitiveIdx];
			UI::pLastSelectedPrimitiveAABB = &m_GltfScene.aabbs[prim.aabbIndex];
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
		m_EditorCamera.controller.setPolarAngle(glm::radians(90.0f));
		m_EditorCamera.controller.setAzimuthAngle(glm::radians(0.0f));
		m_pCurrentCamera = &m_EditorCamera;
	}
	if (EngineImGui::button("Viewport Bottom View"))
	{
		m_EditorCamera.controller.setRadius(50);
		m_EditorCamera.controller.setPolarAngle(glm::radians(-90.0f));
		m_EditorCamera.controller.setAzimuthAngle(glm::radians(0.0f));
		m_pCurrentCamera = &m_EditorCamera;
	}

	if (EngineImGui::button("Viewport Left View"))
	{
		m_EditorCamera.controller.setRadius(50);
		m_EditorCamera.controller.setPolarAngle(glm::radians(0.0f));
		m_EditorCamera.controller.setAzimuthAngle(glm::radians(-90.0f));
		m_pCurrentCamera = &m_EditorCamera;
	}
	if (EngineImGui::button("Viewport Right View"))
	{
		m_EditorCamera.controller.setRadius(50);
		m_EditorCamera.controller.setPolarAngle(glm::radians(0.0f));
		m_EditorCamera.controller.setAzimuthAngle(glm::radians(90.0f));
		m_pCurrentCamera = &m_EditorCamera;
	}

	if (EngineImGui::button("Player Camera"))
	{
		m_pCurrentCamera = &m_UserCamera;
	}
	
	m_UserCamera.displayUI();

	EngineImGui::endWindow();
}

void GltfSample::cleanup()
{
	EngineImGui::cleanup();
}

void GltfSample::createFrameData()
{
	m_FrameData.resize(RenderBackend::NUM_FRAMES_IN_FLIGHT);
	for (size_t frameIdx = 0; frameIdx < RenderBackend::NUM_FRAMES_IN_FLIGHT; frameIdx++)
	{
		m_FrameData[frameIdx].GPUData.uniformBuffer.desc.usageFlags = BufferDesc::UNIFORM_BUFFER;
		m_FrameData[frameIdx].GPUData.uniformBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
		m_FrameData[frameIdx].GPUData.uniformBuffer.desc.sizeBytes = sizeof(FrameData::CPUData);
		pRenderBackend->createBuffer(m_FrameData[frameIdx].GPUData.uniformBuffer, &m_FrameData[frameIdx].CPUData, sizeof(FrameData::CPUData));
	}
}

void GltfSample::updateFrameData()
{
	const int frameIdx = pRenderBackend->getCurrentFrameIndex();
	m_FrameData[frameIdx].CPUData.viewProjection = m_pCurrentCamera->getProjection() * m_pCurrentCamera->getView();
	m_FrameData[frameIdx].CPUData.viewInv = glm::inverse(m_pCurrentCamera->getView());
	m_FrameData[frameIdx].CPUData.projectionInv = glm::inverse(m_pCurrentCamera->getProjection());
	m_FrameData[frameIdx].CPUData.dt = Timer::getTime();
	memcpy(m_FrameData[frameIdx].GPUData.uniformBuffer.mapPtr, &m_FrameData[frameIdx].CPUData, sizeof(m_FrameData[frameIdx].CPUData));
}

int main()
{
	GltfSample app;
	app.init("GltfSample");
	app.runMainLoop();
}
