#pragma once

#include <glm/vec3.hpp>

struct AxisAlignedBoundingBox
{
	glm::vec3 m_pMin{ FLT_MAX, FLT_MAX, FLT_MAX };
	glm::vec3 m_pMax{ FLT_MIN, FLT_MIN, FLT_MIN };
};