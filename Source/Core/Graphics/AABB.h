#pragma once

#include <glm/vec3.hpp>

struct AABB
{
	glm::vec3 pMin{ FLT_MAX, FLT_MAX, FLT_MAX };
	glm::vec3 pMax{ -FLT_MAX, -FLT_MAX, -FLT_MAX };

	glm::vec3 center()
	{
		return (pMin + pMax) * 0.5f;
	}
};