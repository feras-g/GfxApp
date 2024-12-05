RWTexture2D<float4> Input : register(u0, space0);
RWTexture2D<float4> Output : register(u1, space0);

static const int WorkGroupSizeX = 16;
static const int WorkGroupSizeY = 16;
static const int WorkGroupThreadCount = WorkGroupSizeX * WorkGroupSizeY;

groupshared float4 GroupMem[WorkGroupThreadCount];

// https://developer.download.nvidia.com/assets/cuda/files/reduction.pdf

[numthreads(WorkGroupSizeX, WorkGroupSizeY, 1)]
void main(uint3 GroupID : SV_GroupID, uint3 GroupThreadID : SV_GroupThreadID, uint3 DTid : SV_DispatchThreadID)
{
    const uint ThreadIdx = GroupThreadID.y * WorkGroupSizeX + GroupThreadID.x;

    /* Each thread writes its corresponding texel color value in group shared memory */
    GroupMem[ThreadIdx] = Input[DTid.xy];
    GroupMemoryBarrierWithGroupSync(); 

    /* Perform the reduction with sequential adressing */
    for (uint s = WorkGroupThreadCount / 2; s > 0; s >>= 1)
    {
        if(ThreadIdx < s)
        {
            GroupMem[ThreadIdx] += GroupMem[ThreadIdx + s];
        }
        GroupMemoryBarrierWithGroupSync();
    }

    if (ThreadIdx == 0)
    {
        /* After reduction, the sum is stored in the 0th index */
        Output[GroupID.xy] = GroupMem[0] / WorkGroupThreadCount;
    }
}