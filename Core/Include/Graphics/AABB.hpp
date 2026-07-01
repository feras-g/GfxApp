#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_AABB_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_AABB_HPP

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

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_AABB_HPP
