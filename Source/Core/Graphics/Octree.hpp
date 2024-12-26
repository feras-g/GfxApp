#pragma once

#include <Core/Graphics/AxisAlignedBoundingBox.h>

struct OctreeNode
{
	AABB aabb;
	OctreeNode* children[8];
};