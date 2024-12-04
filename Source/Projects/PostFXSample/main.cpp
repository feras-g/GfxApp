#include <Core/App/BaseSampleApp.h>
#include <Core/EngineImGui.h>
#include <Core/Util/Timer.h>
#include <Core/Util/Utils.h>
#include <Core/Graphics/Renderers/FullscreenPass.h>
#include <Core/Image.h>

/*
	Sample App to try PostFX techniques
	Takes an input image, applies PostFX to it and displays it

	TODO: https://nyorain.github.io/mipmap-compute-shader.html
*/

// Size of a workgroup in each dimension X, Y
constexpr uint32_t WorkGroupCountX = 16;
constexpr uint32_t WorkGroupCountY = 16;

class PostFXSample : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void update(float dt) override;
	void render() override;
	void cleanup() override;

	void createTextures();
	void initComputeTechniques();			// Compute
	void initFullscreenQuadTechniques();	// Rasterization

	struct TechniqueConfig
	{
		glm::uvec3 numWorkGroups{ WorkGroupCountX, WorkGroupCountY, 1 };
		Shader shader;
		Texture outputTex;
		ComputePipeline pipeline;
		DescriptorSet descriptorSet;

		struct PushConstantRange
		{
		} pc;
	};

	enum class TechniqueType
	{
		PARALLEL_REDUCTION, // https://nyorain.github.io/mipmap-compute-shader.html
		COUNT,
	};

	/*
		Dispatches a compute shader corresponding to the postFX technique
	*/
	void dispatchComputeTechnique(const TechniqueConfig& config);
	
	/* Fullscreen FX */
	FullscreenPass m_FullscreenPass;
	void renderFullscreenQuadTechniques(CommandBuffer cmdBuffer);

protected:
	Image m_InputImage;
	Texture m_InputTex;

	std::array<const char*, (size_t)TechniqueType::COUNT> m_TechniqueNames
	{
		"PARALLEL REDUCTION",
	};

	std::array<TechniqueConfig, (size_t)TechniqueType::COUNT> m_TechniqueConfigs;

	Shader m_ShaderFullscreenIdentity;

	int m_CurrentTechnique = 0;

	/* Contains the input and output texture descriptors */
	DescriptorSet m_DescriptorSetFullscreenPass;
};

void PostFXSample::sampleInit()
{
	EngineImGui::init(App::pWindow->getHandle(), App::pRenderBackend.get());
	createTextures();
	initComputeTechniques();
	initFullscreenQuadTechniques();
	LOG_INFO("Initialized PostFXSample");
}

void PostFXSample::update(float dt)
{
	EngineImGui::update(dt);
	EngineImGui::beginWindow(m_TechniqueNames[m_CurrentTechnique]);

	EngineImGui::text("Input Image (%ix%i): ", m_InputImage.imageInfo.width, m_InputImage.imageInfo.height);
	EngineImGui::image(m_InputTex, "Input");
	EngineImGui::image(m_TechniqueConfigs[m_CurrentTechnique].outputTex, "Output");
	EngineImGui::text("Output Image (%ix%i) : ", m_TechniqueConfigs[m_CurrentTechnique].outputTex.desc.width, m_TechniqueConfigs[m_CurrentTechnique].outputTex.desc.height);
	EngineImGui::endWindow();


	EngineImGui::beginWindow("PostFX");
	m_CurrentTechnique = EngineImGui::listBox("PostFX Techniques", m_TechniqueNames.data(), m_TechniqueNames.size());
	if (EngineImGui::button("Dispatch"))
	{
		LOG_INFO("Dispatching {}", m_TechniqueNames[m_CurrentTechnique]);
		const TechniqueConfig& config = m_TechniqueConfigs[(size_t)m_CurrentTechnique];
		dispatchComputeTechnique(config);
	}

	const char* const compileStatusFailed = "LAST COMPILE UNSUCCESSFUL";
	const char* const compileStatusSuccess = "LAST COMPILE SUCCESSFUL";

	static bool lastCompileSuccessful = true;

	if (lastCompileSuccessful)
	{
		EngineImGui::textGreen(compileStatusSuccess);
	}
	else
	{
		EngineImGui::textRed(compileStatusFailed);
	}

	if (EngineImGui::button("Recompile"))
	{
		LOG_INFO("Recompiling {}", m_TechniqueNames[m_CurrentTechnique]);

		lastCompileSuccessful = pRenderBackend->recompileShader(m_TechniqueConfigs[m_CurrentTechnique].shader);
		pRenderBackend->createComputePipeline(m_TechniqueConfigs[m_CurrentTechnique].pipeline);
	}

	EngineImGui::endWindow();

	m_FullscreenPass.displayUI();

	//printf("Updating PostFXSample\n");
}

void PostFXSample::render()
{
	CommandBuffer cmdBuffer;
	pRenderBackend->beginFrameCommandBuffer(cmdBuffer, QueueFamily::QF_GRAPHICS);
	pRenderBackend->beginRenderPassSwapchain();
	EngineImGui::render(cmdBuffer);
	pRenderBackend->endRenderPass();
	pRenderBackend->submitFrameCommandBuffer(QueueFamily::QF_GRAPHICS);
}

void PostFXSample::cleanup()
{
	pRenderBackend->waitIdleGPU();
	EngineImGui::cleanup();
	App::cleanup();
}

void PostFXSample::createTextures()
{
	// Input
	m_InputImage.loadFromFile(GenericUtils::getWorkingDirectoryPath() + "/Assets/Images/1024x1024_sponza_curtain.jpg");
	m_InputTex.debugName = "PostFX Input";
	m_InputTex.desc.format = Format::R8G8B8A8_UNORM;
	m_InputTex.desc.width = m_InputImage.imageInfo.width;
	m_InputTex.desc.height = m_InputImage.imageInfo.height;
	m_InputTex.desc.imageAspect = ImageAspect::ASPECT_COLOR;
	m_InputTex.desc.imageUsage = static_cast<ImageUsage>(ImageUsage::USAGE_STORAGE | ImageUsage::USAGE_SAMPLED);
	m_InputTex.desc.imageLayout = ImageLayout::UNDEFINED;
	pRenderBackend->createTexture(m_InputTex, m_InputImage.getDataPtr(), m_InputImage.getSizeBytes(), false);
}

void PostFXSample::initComputeTechniques()
{
	/* Initialize each compute shader technique (shaders, pipelines) */
	{
		constexpr int downscaleFactor = 2;
		TechniqueConfig& parallelReductionConfig = m_TechniqueConfigs[(size_t)TechniqueType::PARALLEL_REDUCTION];

		parallelReductionConfig.numWorkGroups = { m_InputImage.imageInfo.width / WorkGroupCountX, m_InputImage.imageInfo.height / WorkGroupCountY,1 };

		// Create shader
		parallelReductionConfig.shader.desc.stage = ShaderStage::SHADER_STAGE_COMPUTE;
		parallelReductionConfig.shader.desc.shaderFilename = "ParallelReduction.comp.hlsl";
		pRenderBackend->createShader(parallelReductionConfig.shader);

		// Create output texture
		Texture& outputTex = parallelReductionConfig.outputTex;
		outputTex.debugName = "PostFX Output";
		outputTex.desc = m_InputTex.desc;
		outputTex.desc.width = m_InputImage.imageInfo.width / downscaleFactor;
		outputTex.desc.height = m_InputImage.imageInfo.height / downscaleFactor;
		outputTex.desc.imageUsage = static_cast<ImageUsage>(ImageUsage::USAGE_STORAGE | ImageUsage::USAGE_SAMPLED);
		outputTex.desc.imageLayout = ImageLayout::UNDEFINED;
		pRenderBackend->createTexture(outputTex, nullptr, 0, false);

		// Create descriptor set
		{
			parallelReductionConfig.descriptorSet.desc.layout.bindings.push_back(
				{
					.debugName = "Descriptor Binding : Input Combined Image Sample",
					.bindingNumber = 0,
					.descriptorCount = 1,
					.descriptorType = DescriptorType::STORAGE_IMAGE,
					.shaderStages = ShaderStage::SHADER_STAGE_COMPUTE,
					.imageDescriptorData
					{
						{ m_InputTex.gfxApiResourceHandle, ImageLayout::GENERAL }
					}
				});

			parallelReductionConfig.descriptorSet.desc.layout.bindings.push_back(
				{
					.debugName = "Descriptor Binding : Output Storage Image",
					.bindingNumber = 1,
					.descriptorCount = 1,
					.descriptorType = DescriptorType::STORAGE_IMAGE,
					.shaderStages = ShaderStage::SHADER_STAGE_COMPUTE,
					.imageDescriptorData
					{
						{ outputTex.gfxApiResourceHandle, ImageLayout::GENERAL }
					}
				});
			pRenderBackend->createDescriptorSet(parallelReductionConfig.descriptorSet);
		}

		// Create compute pipeline
		ComputePipeline& pipeline = parallelReductionConfig.pipeline;
		pipeline.debugName = "Parallel Reduction";
		pipeline.desc.CS = parallelReductionConfig.shader.gfxApiResourceHandle;
		pipeline.desc.descriptorSetLayouts.push_back(parallelReductionConfig.descriptorSet.desc.layout);
		pipeline.desc.pushConstantRanges.push_back({0, sizeof(parallelReductionConfig.pc), ShaderStage::SHADER_STAGE_COMPUTE});
		pRenderBackend->createComputePipeline(pipeline);
	}

}

void PostFXSample::initFullscreenQuadTechniques()
{
	m_DescriptorSetFullscreenPass.desc.layout.bindings.push_back(
		{
			.debugName = "Descriptor Binding : Fullscreen Pass Input",
			.bindingNumber = 0,
			.descriptorCount = 1,
			.descriptorType = DescriptorType::COMBINED_IMAGE_SAMPLER,
			.shaderStages = ShaderStage::SHADER_STAGE_FRAGMENT,
			.imageDescriptorData
			{
				{ m_InputTex.gfxApiResourceHandle, ImageLayout::SHADER_READ_ONLY }
			}
		});
	pRenderBackend->createDescriptorSet(m_DescriptorSetFullscreenPass);

	m_ShaderFullscreenIdentity.desc.shaderFilename = "FullscreenFX_Identity.frag.hlsl";
	m_ShaderFullscreenIdentity.desc.stage = ShaderStage::SHADER_STAGE_FRAGMENT;
	pRenderBackend->createShader(m_ShaderFullscreenIdentity);

	std::array<DescriptorSetLayout, 1> descriptorSetLayouts
	{
		m_DescriptorSetFullscreenPass.desc.layout
	};

	m_FullscreenPass.init(*pRenderBackend, m_ShaderFullscreenIdentity, descriptorSetLayouts, 1, 1);
}

void PostFXSample::dispatchComputeTechnique(const TechniqueConfig& config)
{
	double start = Timer::getTime();
	{
		const ComputePipeline& pipeline = config.pipeline;

		CommandBuffer cmdBuffer;
		pRenderBackend->beginSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_COMPUTE);
		pRenderBackend->bindDescriptorSet(cmdBuffer, 0, pipeline, config.descriptorSet);
		pRenderBackend->bindPipeline(cmdBuffer, pipeline);
		pRenderBackend->pushConstants(cmdBuffer, pipeline, ShaderStage::SHADER_STAGE_COMPUTE, 0, sizeof(config.pc), &config.pc);
		pRenderBackend->dispatch(cmdBuffer, config.numWorkGroups.x, config.numWorkGroups.y, 1);
		pRenderBackend->submitSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_COMPUTE);
	}
	double end = Timer::getTime();
	LOG_INFO("Elapsed CPU time (ms) : {}", end-start);
}

void PostFXSample::renderFullscreenQuadTechniques(CommandBuffer cmdBuffer)
{
	pRenderBackend->setPolygonMode(PolygonMode::FILL);
	pRenderBackend->bindDescriptorSet(cmdBuffer, 0, m_FullscreenPass.getGraphicsPipeline(), m_DescriptorSetFullscreenPass);
	m_FullscreenPass.bindPipeline(*pRenderBackend, cmdBuffer);
	m_FullscreenPass.beginRenderPass(*pRenderBackend, cmdBuffer);
	m_FullscreenPass.endRenderPass(*pRenderBackend, cmdBuffer);
}

int main()
{
	PostFXSample app;
	app.init("PostFXSample");
	app.runMainLoop();
}
