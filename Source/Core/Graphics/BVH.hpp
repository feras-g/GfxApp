#pragma once

#include <span>

#include "Core/Graphics/Triangle.hpp"
#include "Core/Graphics/AxisAlignedBoundingBox.h"

struct BVHNode
{
	AxisAlignedBoundingBox aabb;
	uint32_t leftChild;
	// right child index is always leftChild index + 1
	uint32_t firstTriangle;
	uint32_t triangleCount;

	bool isLeaf() { return triangleCount > 0; }
};

class BVH
{
public:
	/*
	 *	Builds the BVH
	 * 
	 *	@param triangleIds The indices of the mesh' triangles, that will be modified by the BVH building step, reordering them
	 *	@param triangleData The mesh' triangle data, not modifiable
	 */
	void build(std::span<uint32_t> triangleIds, std::span<const Triangle> triangleData);
protected:
	uint32_t m_nodesInitialized = 0;
	void updateNodeBounds(uint32_t nodeIdx, std::span<uint32_t> triangleIds, std::span<const Triangle> triangleData);
	void subdivide(uint32_t nodeIdx, std::span<uint32_t> triangleIds, std::span<const Triangle> triangleData);
	std::vector<BVHNode> m_bvhNodes;
};