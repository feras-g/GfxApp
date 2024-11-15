#pragma once

#include <Core/Graphics/AxisAlignedBoundingBox.h>

struct OctreeNode
{
	AxisAlignedBoundingBox aabb;
	OctreeNode* children[8];
};