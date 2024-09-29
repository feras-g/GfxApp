/* https://github.com/microsoft/DirectXShaderCompiler/wiki/Vulkan-combined-image-sampler-type */

struct PSInput
{
	[[vk::location(0)]] float2 UV : TEXCOORD0;
};

// [[vk::combinedImageSampler]][[vk::binding(0)]]
// Texture2D texture;
// [[vk::combinedImageSampler]][[vk::binding(0)]]
// SamplerState tex_sampler;

float4 main(PSInput input) : SV_TARGET
{
	// return texture.Sample(tex_sampler, input.UV);
	return float4(input.UV.rg, 0, 1);
}