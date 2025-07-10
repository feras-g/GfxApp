struct PSInput
{
	[[vk::location(0)]] float2 TexCoord : TEXCOORD0;
};

float4 main(PSInput input) : SV_TARGET
{
	return float4(input.TexCoord.rg, 1.0f, 1.0f);
}