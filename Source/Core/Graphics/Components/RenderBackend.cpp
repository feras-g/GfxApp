#include "RenderBackend.h"

Sampler RenderBackend::GetSampler(SamplerType samplerType)
{
	static Sampler s_Samplers[(int)SamplerType::COUNT];
	static bool s_SamplersCreated = false;

	if (not s_SamplersCreated)
	{
		s_Samplers[(int)SamplerType::CLAMP_LINEAR].desc.filtering = { TexelFilter::LINEAR, TexelFilter::LINEAR, TexelFilter::LINEAR };
		s_Samplers[(int)SamplerType::CLAMP_LINEAR].desc.addressMode = { SamplerAddressMode::CLAMP_TO_BORDER, SamplerAddressMode::CLAMP_TO_BORDER, SamplerAddressMode::CLAMP_TO_BORDER };

		s_Samplers[(int)SamplerType::CLAMP_NEAREST].desc.filtering = { TexelFilter::NEAREST, TexelFilter::NEAREST, TexelFilter::NEAREST };
		s_Samplers[(int)SamplerType::CLAMP_NEAREST].desc.addressMode = { SamplerAddressMode::CLAMP_TO_BORDER, SamplerAddressMode::CLAMP_TO_BORDER, SamplerAddressMode::CLAMP_TO_BORDER };

		s_Samplers[(int)SamplerType::REPEAT_LINEAR].desc.filtering = { TexelFilter::LINEAR, TexelFilter::LINEAR, TexelFilter::LINEAR };
		s_Samplers[(int)SamplerType::REPEAT_LINEAR].desc.addressMode = { SamplerAddressMode::REPEAT, SamplerAddressMode::REPEAT, SamplerAddressMode::REPEAT };

		s_Samplers[(int)SamplerType::REPEAT_NEAREST].desc.filtering = { TexelFilter::NEAREST, TexelFilter::NEAREST, TexelFilter::NEAREST };
		s_Samplers[(int)SamplerType::REPEAT_NEAREST].desc.addressMode = { SamplerAddressMode::REPEAT, SamplerAddressMode::REPEAT, SamplerAddressMode::REPEAT };

		for (int i = 0; i < (int)SamplerType::COUNT; i++)
		{
			getOrCreateSampler(s_Samplers[i]);
		}
		s_SamplersCreated = true;
	}

	assert(s_Samplers[(int)samplerType].gfxApiResourceHandle.isValid());

	return s_Samplers[(int)samplerType];
}
	