#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_TRIANGLE_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_TRIANGLE_HPP

#include <glm/vec3.hpp>

struct TriangleIndices
{
	uint32_t idx0;
	uint32_t idx1;
	uint32_t idx2;
};

struct Triangle
{
	glm::vec3 p0 {};
	glm::vec3 p1 {};
	glm::vec3 p2 {};
	glm::vec3 centroid {};

	void computeCentroid()
	{
		centroid = (p0 + p1 + p2) * 0.3333f;
	}
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_TRIANGLE_HPP
