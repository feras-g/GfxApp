#include "RenderBackend.h"

#include <Core/Image.h>
#include <Core/EngineConfig.hpp>
#include <Core/Graphics/Sampler.hpp>
#include <Core/Graphics/Texture.hpp>

const Sampler& RenderBackend::GetOrCreateSampler(SamplerType samplerType)
{
	static Sampler s_Samplers[(int)SamplerType::COUNT];
	static const char* s_SamplerNames[(int)SamplerType::COUNT];
	
	static bool s_SamplersCreated = false;

	if (not s_SamplersCreated)
	{
		s_Samplers[(int)SamplerType::CLAMP_LINEAR].debugName = "Texture Sampler CLAMP (BORDER) LINEAR";
		s_Samplers[(int)SamplerType::CLAMP_LINEAR].desc.addressMode = { SamplerAddressMode::CLAMP_TO_BORDER, SamplerAddressMode::CLAMP_TO_BORDER, SamplerAddressMode::CLAMP_TO_BORDER };
		s_Samplers[(int)SamplerType::CLAMP_LINEAR].desc.filtering = { TexelFilter::LINEAR, TexelFilter::LINEAR, TexelFilter::LINEAR };

		s_Samplers[(int)SamplerType::CLAMP_NEAREST].debugName = "Texture Sampler CLAMP (BORDER) NEAREST";
		s_Samplers[(int)SamplerType::CLAMP_NEAREST].desc.addressMode = { SamplerAddressMode::CLAMP_TO_BORDER, SamplerAddressMode::CLAMP_TO_BORDER, SamplerAddressMode::CLAMP_TO_BORDER };
		s_Samplers[(int)SamplerType::CLAMP_NEAREST].desc.filtering = { TexelFilter::NEAREST, TexelFilter::NEAREST, TexelFilter::NEAREST };

		s_Samplers[(int)SamplerType::REPEAT_LINEAR].debugName = "Texture Sampler REPEAT LINEAR";
		s_Samplers[(int)SamplerType::REPEAT_LINEAR].desc.addressMode = { SamplerAddressMode::REPEAT, SamplerAddressMode::REPEAT, SamplerAddressMode::REPEAT };
		s_Samplers[(int)SamplerType::REPEAT_LINEAR].desc.filtering = { TexelFilter::LINEAR, TexelFilter::LINEAR, TexelFilter::LINEAR };

		s_Samplers[(int)SamplerType::REPEAT_NEAREST].debugName = "Texture Sampler REPEAT NEAREST";
		s_Samplers[(int)SamplerType::REPEAT_NEAREST].desc.addressMode = { SamplerAddressMode::REPEAT, SamplerAddressMode::REPEAT, SamplerAddressMode::REPEAT };
		s_Samplers[(int)SamplerType::REPEAT_NEAREST].desc.filtering = { TexelFilter::NEAREST, TexelFilter::NEAREST, TexelFilter::NEAREST };

		for (int i = 0; i < (int)SamplerType::COUNT; i++)
		{
			GetOrCreateSampler(s_Samplers[i]);
		}
		s_SamplersCreated = true;
	}

	assert(s_Samplers[(int)samplerType].IsValid());

	return s_Samplers[(int)samplerType];
}

void RenderBackend::createDefaultResources()
{
	static Image defaultImage;
	defaultImage.LoadFromFile(EngineConfig::getAssetsBasePath() + "/Images/default.png");

	defaultTexture.debugName = "Fallback Texture";
	defaultTexture.desc.width = (uint32_t)defaultImage.imageInfo.width;
	defaultTexture.desc.height = (uint32_t)defaultImage.imageInfo.height;
	defaultTexture.desc.format = Format::R8G8B8A8_UNORM;
	defaultTexture.desc.imageLayout = ImageLayout::UNDEFINED;
	defaultTexture.desc.imageAspect = ImageAspect::ASPECT_COLOR;
	defaultTexture.desc.imageType = ImageType::TEXTURE_2D;
	defaultTexture.desc.imageUsage = ImageUsage::USAGE_SAMPLED;
	defaultTexture.sampler = GetOrCreateSampler(SamplerType::CLAMP_LINEAR);
	CreateTexture(defaultTexture, defaultImage.GetDataPtr(), defaultImage.GetSizeBytes(), true);

	defaultImageDescriptor.sampler = defaultTexture.sampler;
	defaultImageDescriptor.imageLayout = ImageLayout::SHADER_READ_ONLY;
	defaultImageDescriptor.imageHandle = defaultTexture.GetGfxApiResourceHandle();
}
