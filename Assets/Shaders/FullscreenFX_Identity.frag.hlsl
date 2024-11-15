struct PSInput
{
	[[vk::location(0)]] float2 TexCoord : TEXCOORD0;
};

[[vk::combinedImageSampler]][[vk::binding(0)]]
Texture2D texture;
[[vk::combinedImageSampler]][[vk::binding(0)]]
SamplerState textureSampler;

float4 main(PSInput input) : SV_TARGET
{
	float4 avgs[4];
	float2 uvs[4];

	const float2 texelSize = float2(1.0f / 2.0f, 1.0f / 2.0f);
	const float hx = texelSize.x * 0.5f;
	const float hy = texelSize.y * 0.5f;

	uvs[0] = input.TexCoord - float2(-hx, -hy);
	uvs[1] = input.TexCoord - float2(hx, -hy); 
	uvs[2] = input.TexCoord - float2(-hx, hy); 
	uvs[3] = input.TexCoord - float2(hx, hy); 

	avgs[0] = texture.Sample(textureSampler, uvs[0]);
	avgs[1] = texture.Sample(textureSampler, uvs[1]);
	avgs[2] = texture.Sample(textureSampler, uvs[2]);
	avgs[3] = texture.Sample(textureSampler, uvs[3]);

	float4 outColor = (avgs[0] + avgs[1] + avgs[2] + avgs[3]) * 0.25f;

	return outColor;
}