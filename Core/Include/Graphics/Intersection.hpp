#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_INTERSECTION_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_INTERSECTION_HPP

#include "Graphics/AABB.hpp"

#include <glm/vec3.hpp>

struct Ray
{
	glm::vec3 origin;
	glm::vec3 direction;
};

struct RayBoxIntersectionResult
{
	bool success = false;
	float tmin = FLT_MAX;
	float tmax = -FLT_MAX;
};

class IntersectionTests
{
public:
	static RayBoxIntersectionResult rayAABB(const Ray& ray, const AABB& aabb);
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_INTERSECTION_HPP
