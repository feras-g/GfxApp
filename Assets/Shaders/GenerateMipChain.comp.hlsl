/* A descriptor array where each descriptor is a mip level */
RWTexture2D<float4> input[] : register(u0, space0);

static const int WorkGroupSizeX = 16;
static const int WorkGroupSizeY = 16;

struct PushConstants
{
    uint srcMipLevel;
    uint dstMipLevel;
};

[[vk::push_constant]] ConstantBuffer<PushConstants> pc;

[numthreads(WorkGroupSizeX, WorkGroupSizeY, 1)]
void main(uint3 GroupID : SV_GroupID, uint3 GroupThreadID : SV_GroupThreadID, uint3 DTid : SV_DispatchThreadID)
{
    /* Dowscales source mip by 2 by averaging four texels */

    const uint2 srcMipPixelCoord = DTid.xy * 2;

    float4 color = 0;

    color += input[pc.srcMipLevel][srcMipPixelCoord + uint2(0, 0)];
    color += input[pc.srcMipLevel][srcMipPixelCoord + uint2(1, 0)];
    color += input[pc.srcMipLevel][srcMipPixelCoord + uint2(0, 1)];
    color += input[pc.srcMipLevel][srcMipPixelCoord + uint2(1, 1)];

    color *= 0.25f;

    input[pc.dstMipLevel][DTid.xy] = color;
}