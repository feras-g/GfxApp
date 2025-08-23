/* A descriptor array where each descriptor is a mip level */
RWTexture2D<float4> MipLevels[] : register(u0, space0);

static const int WorkGroupSizeX = 16;
static const int WorkGroupSizeY = 16;

struct PushConstants
{
    uint SrcMipIndex;
    uint DstMipIndex;
    uint SrcWidth;
    uint SrcHeight;
};

[[vk::push_constant]] ConstantBuffer<PushConstants> PC;

[numthreads(WorkGroupSizeX, WorkGroupSizeY, 1)]
void main(uint3 GroupID : SV_GroupID, uint3 GroupThreadID : SV_GroupThreadID, uint3 DTid : SV_DispatchThreadID)
{
    const uint2 PixelCoordSrcMip = DTid.xy * 2;

    if (PixelCoordSrcMip.x < PC.SrcWidth - 1 && PixelCoordSrcMip.y < PC.SrcHeight - 1)
    {
        float4 Color = 0;

        Color += MipLevels[PC.SrcMipIndex][PixelCoordSrcMip + uint2(0, 0)];
        Color += MipLevels[PC.SrcMipIndex][PixelCoordSrcMip + uint2(1, 0)];
        Color += MipLevels[PC.SrcMipIndex][PixelCoordSrcMip + uint2(0, 1)];
        Color += MipLevels[PC.SrcMipIndex][PixelCoordSrcMip + uint2(1, 1)];

        MipLevels[PC.DstMipIndex][DTid.xy] = Color * 0.25f;
    }

}