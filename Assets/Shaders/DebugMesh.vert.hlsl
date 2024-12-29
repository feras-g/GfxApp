#define kMaxInstancesPerMesh 262144

struct VSInput
{
	[[vk::location(0)]] float4 Pos : POSITION0;
	uint instanceId : SV_InstanceID;
};

struct FrameInfo
{
    float4x4 viewProjection;
    float4x4 viewInv;
    float4x4 projectionInv;
	float dt;
};

struct InstanceInfo
{
	float4x4 model;
};

cbuffer frameInfo : register(b0, space0) { FrameInfo frameInfo; }
StructuredBuffer<InstanceInfo> instanceBuffer : register(t0, space1);

struct PushConstants
{
    float4x4 worldMatrix;
    float4 color;
};

[[vk::push_constant]] ConstantBuffer<PushConstants> PC;

struct VSOutput
{
	float4 Pos : SV_POSITION;
};

VSOutput main(VSInput input)
{
	VSOutput output = (VSOutput)0;
	float4x4 worlMatrix = mul(PC.worldMatrix, instanceBuffer[input.instanceId].model);
	output.Pos = mul(frameInfo.viewProjection, mul(worlMatrix, float4(input.Pos.xyz, 1.0)));
	return output;
}