#pragma once

#include <glm/vec3.hpp>

struct TriangleIndices
{
	uint32_t idx0;
	uint32_t idx1;
	uint32_t idx2;
};

struct Triangle
{
	glm::vec3 p0;
	glm::vec3 p1;
	glm::vec3 p2;
};