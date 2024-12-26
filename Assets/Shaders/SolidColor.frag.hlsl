struct PushConstants
{
    float4 color;
    float4 scale;
};

[[vk::push_constant]] ConstantBuffer<PushConstants> PC;
float4 main() : SV_TARGET
{
	return PC.color;
}