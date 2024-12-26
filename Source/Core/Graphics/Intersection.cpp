#include "Intersection.hpp"

Ray_AABB_IntersectionResult IntersectionTests::rayAABB(const Ray& ray, const AABB& aabb)
{
	Ray_AABB_IntersectionResult result;

	float tmin = (aabb.pMin.x - ray.o.x) / ray.d.x;
	float tmax = (aabb.pMax.x - ray.o.x) / ray.d.x;

	if (tmin > tmax) std::swap(tmin, tmax);

	float tymin = (aabb.pMin.y - ray.o.y) / ray.d.y;
	float tymax = (aabb.pMax.y - ray.o.y) / ray.d.y;

	if (tymin > tymax) std::swap(tymin, tymax);

	if ((tmin > tymax) || (tymin > tmax))
	{
		result.isIntersecting = false;
		return result;
	}

	if (tymin > tmin) tmin = tymin;
	if (tymax < tmax) tmax = tymax;

	float tzmin = (aabb.pMin.z - ray.o.z) / ray.d.z;
	float tzmax = (aabb.pMax.z - ray.o.z) / ray.d.z;

	if (tzmin > tzmax) std::swap(tzmin, tzmax);

	if ((tmin > tzmax) || (tzmin > tmax))
	{
		result.isIntersecting = false;
		return result;
	}

	if (tzmin > tmin) tmin = tzmin;
	if (tzmax < tmax) tmax = tzmax;

	result.isIntersecting = true;
	result.tmin = tmin;
	result.tmax = tmax;

	return result;
}