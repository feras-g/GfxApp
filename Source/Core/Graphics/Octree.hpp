#pragma once

#include <Core/Graphics/AABB.h>

struct OctreeNode
{
	AABB aabb;
	OctreeNode* children[8];
};