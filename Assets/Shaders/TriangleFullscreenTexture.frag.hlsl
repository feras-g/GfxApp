struct PSInput
{
	[[vk::location(0)]] float2 TexCoord : TEXCOORD0;
};

[[vk::combinedImageSampler]][[vk::binding(0)]]
Texture2D Texture;
[[vk::combinedImageSampler]][[vk::binding(0)]]
SamplerState TextureSampler;

float4 main(PSInput input) : SV_TARGET
{
	return Texture.Sample(TextureSampler, input.TexCoord);
}