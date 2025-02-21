#pragma once

#include <glm/vec3.hpp>

#include <Core/Graphics/AABB.h>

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