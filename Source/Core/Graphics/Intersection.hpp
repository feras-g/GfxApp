#pragma once

#include <glm/vec3.hpp>

#include <Core/Graphics/AxisAlignedBoundingBox.h>

struct Ray
{
	glm::vec3 o;
	glm::vec3 d;
};

struct Ray_AABB_IntersectionResult
{
	bool isIntersecting = false;
	float tmin = FLT_MAX;
	float tmax = -FLT_MAX;
};

class IntersectionTests
{
public:
	static Ray_AABB_IntersectionResult rayAABB(const Ray& ray, const AABB& aabb);
};