#include "BVH.hpp"

#include <algorithm>

#include <glm/glm.hpp>

#include <Core/Graphics/Renderers/DebugMeshes.hpp>
#include <Core/Util/Logger.h>
#include <Core/Util/Timer.h>

void BVH::build(std::span<const Triangle> triangles)
{
	double startBvhBuild = Timer::getTime();
	/* We have at most 2*N-1 nodes in the BVH */
	m_bvhNodes.resize(2 * triangles.size() - 1);

	/* Initialize a sorted list of triangle indices, that will be reordered by the bvh build depending on a heuristic */
	std::vector<uint32_t> triangleIndices(triangles.size());
	for (size_t i = 0; i < triangles.size(); i++)
	{
		triangleIndices[i] = i;
	}

	/* All triangles are assigned to the root node at the beginning */
	m_bvhNodes[0].leftChild = 0;
	m_bvhNodes[0].firstTriangle = 0;
	m_bvhNodes[0].triangleCount = triangles.size();
	m_nodesInitialized++;

	updateNodeBounds(0, triangleIndices, triangles);
	subdivide(0, triangleIndices, triangles);
	double endBvhBuild = Timer::getTime();

	LOG_INFO("BVH : build took {} s ({} nodes initialized)", endBvhBuild - startBvhBuild, m_nodesInitialized);

	/* Debug meshes */
	double startAddBvhDebugMeshes = Timer::getTime();
	for (size_t i = 0; i < m_nodesInitialized; i++)
	{
		BVHNode& node = m_bvhNodes[i];
		glm::mat4 m = glm::translate(glm::identity<glm::mat4>(), (node.aabb.pMin + node.aabb.pMax) * 0.5f);
		m = glm::scale(m, (node.aabb.pMax - node.aabb.pMin));
		//DebugLineRenderer::addCube(m);
	}
	DebugLineRenderer::getMesh(DebugMeshType::UNIT_CUBE).updateInstanceDataGPU();
	double endAddBvhDebugMeshes = Timer::getTime();
	LOG_INFO("BVH : adding debug meshes took {} s", endAddBvhDebugMeshes - startAddBvhDebugMeshes);
}

void BVH::updateNodeBounds(uint32_t nodeIdx, std::span<uint32_t> triangleIds, std::span<const Triangle> triangleData)
{
	BVHNode& bvhNode = m_bvhNodes[nodeIdx];

	for (size_t i = 0; i < bvhNode.triangleCount; i++)
	{
		const Triangle& tri = triangleData[triangleIds[bvhNode.firstTriangle + i]];

		bvhNode.aabb.pMin = glm::min(bvhNode.aabb.pMin, tri.p0);
		bvhNode.aabb.pMin = glm::min(bvhNode.aabb.pMin, tri.p1);
		bvhNode.aabb.pMin = glm::min(bvhNode.aabb.pMin, tri.p2);

		bvhNode.aabb.pMax = glm::max(bvhNode.aabb.pMax, tri.p0);
		bvhNode.aabb.pMax = glm::max(bvhNode.aabb.pMax, tri.p1);
		bvhNode.aabb.pMax = glm::max(bvhNode.aabb.pMax, tri.p2);
	}
}

void BVH::subdivide(uint32_t nodeIdx, std::span<uint32_t> triangleIds, std::span<const Triangle> triangleData)
{
	BVHNode& bvhNode = m_bvhNodes[nodeIdx];

	/*
	 *  Intuitively, we would end the recursion if the triangle count
	 *  in a node is equal to 1, because we cannot split it anymore.
	 *  
	 *  However, quads are represented by 2 fused triangles, we cannot split
	 *  them, so we must end the recursion when the triangle count is lower or equal to 2 to handle this case.
	 */
	if (bvhNode.triangleCount <= 2) return;

	/* Split the current bounding box along the largest axis (x, y or z) */
	glm::vec3 aabbExtent = bvhNode.aabb.pMax - bvhNode.aabb.pMin;

	int axis = 0;
	if (aabbExtent.y > aabbExtent[axis])
	{
		axis = 1;
	}
	if (aabbExtent.z > aabbExtent[axis])
	{
		axis = 2;
	}

	float splitPoint = bvhNode.aabb.pMin[axis] + aabbExtent[axis] * 0.5f; // mid-point relative to the aabb's min corner

	/* Split triangles into two groups : left of the split point | right of the split point */
	int i = bvhNode.firstTriangle;	// array index of first triangle
	int j = (i + bvhNode.triangleCount) - 1; // array index of last triangle
	while (i <= j)
	{
		if (triangleData[triangleIds[i]].centroid[axis] < splitPoint)
		{
			i++;
		}
		else
		{
			std::swap(triangleIds[i], triangleIds[j]);
			j--;
		}
	}

	uint32_t leftCount = i - bvhNode.firstTriangle;

	if (leftCount == 0 || leftCount == bvhNode.triangleCount) return;

	/* Initialize child nodes for the two new groups */
	int leftChild = m_nodesInitialized++;
	int rightChild = m_nodesInitialized++;

	bvhNode.leftChild = leftChild;

	// Left
	m_bvhNodes[leftChild].firstTriangle = bvhNode.firstTriangle;
	m_bvhNodes[leftChild].triangleCount = leftCount;

	// Right
	m_bvhNodes[rightChild].firstTriangle = i;
	m_bvhNodes[rightChild].triangleCount = bvhNode.triangleCount - leftCount;

	bvhNode.triangleCount = 0;

	updateNodeBounds(leftChild, triangleIds, triangleData);
	updateNodeBounds(rightChild, triangleIds, triangleData);

	subdivide(leftChild, triangleIds, triangleData);
	subdivide(rightChild, triangleIds, triangleData);
}
