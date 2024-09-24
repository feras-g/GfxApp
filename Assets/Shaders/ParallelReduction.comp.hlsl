[[vk::image_format("rgba8")]]
RWTexture2D<float4> input : register(u0, space0);

[[vk::image_format("rgba8")]]
RWTexture2D<float4> ouput : register(u1, space0);

// Workgroup dimension
static const uint WGSize = 8;
// Workgroup size
static const uint TotalNumThreads = WGSize * WGSize;

// Group shared memory
groupshared float4 SharedMem[TotalNumThreads];

[numthreads(WGSize, WGSize, 1)]
void main(uint3 GroupID : SV_GroupID, uint3 GroupThreadID : SV_GroupThreadID, uint3 DTid : SV_DispatchThreadID)
{
    // 2D index of thread in its workgroup -> 1D index
    const uint ThreadIdx = GroupThreadID.y * WGSize + GroupThreadID.x;

    // DEBUG: clears image
    ouput[DTid.xy] = float4(GroupThreadID.xy, 0.0f, 1.0f);
    SharedMem[ThreadIdx] = 0.0f;
}