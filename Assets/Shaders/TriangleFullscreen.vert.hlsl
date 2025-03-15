struct VSInput
{
	uint VertexIndex : SV_VertexID;
};

struct VSOutput
{
	float4 Pos : SV_POSITION;
	[[vk::location(0)]] float2 TexCoord : TEXCOORD0;
};

VSOutput main(uint VertexIndex : SV_VertexID)
{
	VSOutput output = (VSOutput)0;
	float2 uv = float2((VertexIndex << 1) & 2, VertexIndex & 2);
	output.Pos = float4(uv * float2(2, -2) + float2(-1, 1), 0, 1); // https://wallisc.github.io/rendering/2021/04/18/Fullscreen-Pass.html
	output.TexCoord = float2(uv.x, 1 - uv.y);

	return output;
}