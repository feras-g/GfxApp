struct PushConstants
{
    float4x4 worldMatrix;
    float4 color;
};
[[vk::push_constant]] ConstantBuffer<PushConstants> PC;

float4 main() : SV_TARGET
{
	return PC.color;
}