#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_BVH_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_BVH_HPP

#include <span>

#include "Graphics/Triangle.hpp"
#include "Graphics/AABB.hpp"

struct BVHNode
{
	AABB aabb;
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
	 *	@param triangles The mesh' triangles as triplet of vertex positions, not modifiable
	 */
	void build(std::span<const Triangle> triangles);
protected:
	uint32_t m_nodesInitialized = 0;
	void updateNodeBounds(uint32_t nodeIdx, std::span<uint32_t> triangleIds, std::span<const Triangle> triangleData);
	void subdivide(uint32_t nodeIdx, std::span<uint32_t> triangleIds, std::span<const Triangle> triangleData);
	std::vector<BVHNode> m_bvhNodes;
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_BVH_HPP
