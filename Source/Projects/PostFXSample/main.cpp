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
constexpr uint32_t POSTFX_WORKGROUP_DIMENSION = 8;

struct ColorRGBA8
{
	/* 32-bit color */
	uint8_t R = 0;
	uint8_t G = 0;
	uint8_t B = 0;
	uint8_t A = 0;

	static constexpr ColorRGBA8 RED() { return ColorRGBA8(255, 0, 0, 255); }
	static constexpr ColorRGBA8 GREEN() { return ColorRGBA8(0, 255, 0, 255); }
	static constexpr ColorRGBA8 BLUE() { return ColorRGBA8(0, 0, 255, 255); }
	static constexpr ColorRGBA8 BLACK() { return ColorRGBA8(0, 0, 0, 255); }
	static constexpr ColorRGBA8 WHITE() { return ColorRGBA8(255, 255, 255, 255); }
	static constexpr ColorRGBA8 MAGENTA() { return ColorRGBA8(255, 0, 255, 255); }
};

static uint32_t to1D(uint32_t x, uint32_t y, uint32_t width)
{
	return (y * width + x);
}

class PostFXSample : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void update(float dt) override;
	void render() override;
	void cleanup() override;

	void createTextures();
	void createShaders();

	enum class Techniques
	{
		PARALLEL_REDUCTION, // https://nyorain.github.io/mipmap-compute-shader.html
		//BLUR,
		//BLOOM,
		COUNT,
	};

	/*
		Dispatches the compute sha	der corresponding to the postFX technique
	*/
	void dispatchComputeShader(Techniques technique);
	
	/* Fullscreen FX */
	FullscreenPass m_FullscreenPass;
	void createFullscreenPass();
	void doFullscreenPass(CommandBuffer cmdBuffer);

protected:
	Image m_InputImageData;
	Texture m_Input;
	Texture m_Output;

	std::array<Shader, (size_t)Techniques::COUNT> m_Shaders;
	std::array<ComputePipeline, (size_t)Techniques::COUNT> m_Pipelines;

	std::array<const char*, (size_t)Techniques::COUNT> m_TechniquesNames
	{
		"PARALLEL_REDUCTION",
		//"BLUR",
		//"BLOOM"
	};

	Shader m_ShaderFullscreenIdentity;

	DescriptorSet m_DescriptorSet;
};

void PostFXSample::sampleInit()
{
	EngineImGui::init(App::pWindow->getHandle(), App::pRenderBackend.get());
	createTextures();
	createShaders();
	createFullscreenPass();
	LOG_INFO("Initialized PostFXSample");
}

void PostFXSample::update(float dt)
{
	EngineImGui::update(dt);
	EngineImGui::beginWindow("PostFX Viewer");
	EngineImGui::image(m_Input, "Input");
	EngineImGui::image(m_Output, "Output");
	EngineImGui::endWindow();

	EngineImGui::beginWindow("PostFX");
	int currentTechnique = EngineImGui::listBox("PostFX Techniques", m_TechniquesNames.data(), m_TechniquesNames.size());
	if (EngineImGui::button("Dispatch"))
	{
		LOG_INFO("Dispatching {}", m_TechniquesNames[currentTechnique]);
		dispatchComputeShader(static_cast<Techniques>(currentTechnique));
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
		LOG_INFO("Recompiling {}", m_TechniquesNames[currentTechnique]);

		lastCompileSuccessful = pRenderBackend->recompileShader(m_Shaders[currentTechnique]);
		pRenderBackend->createComputePipeline(m_Pipelines[currentTechnique]);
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

	pRenderBackend->setPolygonMode(PolygonMode::FILL);
	doFullscreenPass(cmdBuffer);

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
	m_InputImageData.loadFromFile(GenericUtils::getWorkingDirectoryPath() + "/Assets/Images/2x1_rgb.png");
	m_Input.debugName = "PostFX Input";
	m_Input.desc.format = Format::R8G8B8A8_UNORM;
	m_Input.desc.width = m_InputImageData.imageInfo.width;
	m_Input.desc.height = m_InputImageData.imageInfo.height;
	m_Input.desc.imageAspect = ImageAspect::ASPECT_COLOR;
	m_Input.desc.imageUsage = static_cast<ImageUsage>(ImageUsage::USAGE_STORAGE | ImageUsage::USAGE_SAMPLED);
	pRenderBackend->createTexture(m_Input, m_InputImageData.getDataPtr(), m_InputImageData.getSizeBytes());

	// Ouput
	m_Output.debugName = "PostFX Output";
	m_Output.desc = m_Input.desc;
	m_Output.desc.width = m_InputImageData.imageInfo.width / (POSTFX_WORKGROUP_DIMENSION * 2);
	m_Output.desc.height = m_InputImageData.imageInfo.height / (POSTFX_WORKGROUP_DIMENSION * 2);
	m_Output.desc.imageUsage = static_cast<ImageUsage>(ImageUsage::USAGE_STORAGE | ImageUsage::USAGE_SAMPLED);
	pRenderBackend->createTexture(m_Output, nullptr, 0);
}

void PostFXSample::createShaders()
{
	m_DescriptorSet.desc.layout.bindings.push_back(
		{
			.debugName = "Descriptor Binding : Input Combined Image Sample",
			.bindingNumber = 0,
			.descriptorCount = 1,
			.descriptorType = DescriptorType::STORAGE_IMAGE,
			.shaderStages = ShaderStageFlag::SHADER_STAGE_COMPUTE,
			.imageDescriptorData
			{
				{ m_Input.gfxApiResourceHandle, ImageLayout::GENERAL }
			}
		});
	m_DescriptorSet.desc.layout.bindings.push_back(
		{
			.debugName = "Descriptor Binding : Output Storage Image",
			.bindingNumber = 1,
			.descriptorCount = 1,
			.descriptorType = DescriptorType::STORAGE_IMAGE,
			.shaderStages = ShaderStageFlag::SHADER_STAGE_COMPUTE,
			.imageDescriptorData
			{
				{ m_Output.gfxApiResourceHandle, ImageLayout::GENERAL }
			}
		});
	pRenderBackend->createDescriptorSet(m_DescriptorSet);
	m_Shaders[(size_t)Techniques::PARALLEL_REDUCTION].desc.stage = ShaderStage::SHADER_STAGE_COMPUTE;
	m_Shaders[(size_t)Techniques::PARALLEL_REDUCTION].desc.shaderFilename = "ParallelReduction.comp.hlsl";
	pRenderBackend->createShader(m_Shaders[(size_t)Techniques::PARALLEL_REDUCTION]);

	ComputePipeline& pipeline = m_Pipelines[(size_t)Techniques::PARALLEL_REDUCTION];
	pipeline.debugName = "Parallel Reduction";
	pipeline.desc.CS = m_Shaders[(size_t)Techniques::PARALLEL_REDUCTION].gfxApiResourceHandle;

	std::array<DescriptorSetLayout, 1> descriptorSetLayouts = { m_DescriptorSet.desc.layout };
	pipeline.desc.descriptorSetLayouts = descriptorSetLayouts;
	pRenderBackend->createComputePipeline(pipeline);
}

void PostFXSample::createFullscreenPass()
{
	DescriptorSet descSet;
	descSet.layout.bindings.push_back(
		{
			.debugName = "Descriptor Binding : Fullscreen Pass Input",
			.bindingNumber = 0,
			.descriptorCount = 1,
			.descriptorType = DescriptorType::COMBINED_IMAGE_SAMPLER,
			.shaderStages = ShaderStageFlag::SHADER_STAGE_FRAGMENT,
			.imageDescriptorData
			{
				{ m_Input.gfxApiResourceHandle, ImageLayout::GENERAL }
			}
		});

	m_ShaderFullscreenIdentity.desc.descriptorSets.push_back(descSet);
	m_ShaderFullscreenIdentity.desc.shaderFilename = "FullscreenFX_Identity.frag.hlsl";
	m_ShaderFullscreenIdentity.desc.stage = ShaderStage::SHADER_STAGE_FRAGMENT;
	pRenderBackend->createShader(m_ShaderFullscreenIdentity);


	m_FullscreenPass.init(*pRenderBackend, m_ShaderFullscreenIdentity, 1, 1);
}

void PostFXSample::dispatchComputeShader(Techniques technique)
{
	double start = Timer::getTime();
	const uint32_t workgroupCountX = m_InputImageData.width / POSTFX_WORKGROUP_DIMENSION;
	const uint32_t workgroupCountY = m_InputImageData.height / POSTFX_WORKGROUP_DIMENSION;

	CommandBuffer cmdBuffer;
	pRenderBackend->beginSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_COMPUTE);
	pRenderBackend->bindPipeline(cmdBuffer, m_Pipelines[(size_t)technique]);
	pRenderBackend->dispatch(cmdBuffer, workgroupCountX, workgroupCountY, 1);
	pRenderBackend->submitSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_COMPUTE);
	double end = Timer::getTime();
	LOG_INFO("Elapsed CPU time (ms) : {}", end-start);
}

void PostFXSample::doFullscreenPass(CommandBuffer cmdBuffer)
{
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
