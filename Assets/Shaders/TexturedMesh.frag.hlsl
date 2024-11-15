/* https://github.com/microsoft/DirectXShaderCompiler/wiki/Vulkan-combined-image-sampler-type */

struct PSInput
{
	[[vk::location(0)]] float4 Normal : NORMAL0;
	[[vk::location(1)]] float2 TexCoord : TEXCOORD0;
	[[vk::location(2)]] float4 PosWS : POSITION0;
};

[[vk::combinedImageSampler]][[vk::binding(1)]]
Texture2D texture;
[[vk::combinedImageSampler]][[vk::binding(1)]]
SamplerState texSampler;

float4 main(PSInput input) : SV_TARGET
{
	return texture.Sample(texSampler, input.TexCoord);
}