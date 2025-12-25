#include "Graphics/Intersection.hpp"

RayBoxIntersectionResult IntersectionTests::rayAABB(const Ray& ray, const AABB& aabb)
{
	RayBoxIntersectionResult result;

	float tmin = (aabb.pMin.x - ray.origin.x) / ray.direction.x;
	float tmax = (aabb.pMax.x - ray.origin.x) / ray.direction.x;

	if (tmin > tmax) std::swap(tmin, tmax);

	float tymin = (aabb.pMin.y - ray.origin.y) / ray.direction.y;
	float tymax = (aabb.pMax.y - ray.origin.y) / ray.direction.y;

	if (tymin > tymax) std::swap(tymin, tymax);

	if ((tmin > tymax) || (tymin > tmax))
	{
		result.success = false;
		return result;
	}

	if (tymin > tmin) tmin = tymin;
	if (tymax < tmax) tmax = tymax;

	float tzmin = (aabb.pMin.z - ray.origin.z) / ray.direction.z;
	float tzmax = (aabb.pMax.z - ray.origin.z) / ray.direction.z;

	if (tzmin > tzmax) std::swap(tzmin, tzmax);

	if ((tmin > tzmax) || (tzmin > tmax))
	{
		result.success = false;
		return result;
	}

	if (tzmin > tmin) tmin = tzmin;
	if (tzmax < tmax) tmax = tzmax;

	result.success = true;
	result.tmin = tmin;
	result.tmax = tmax;

	return result;
}