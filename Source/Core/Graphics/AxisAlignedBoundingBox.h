#pragma once

#include <glm/vec3.hpp>
#include <glm/mat4x4.hpp>

class AxisAlignedBoundingBox
{
public:
	/* Updates pmin and pmax if arguments are */
	void set(glm::vec3 pMin, glm::vec3 pMax);
	void transform(glm::mat4 m);

	glm::vec3& getMin() {
		return m_pMin;
	}

	glm::vec3& getMax() {
		return m_pMax;
	}
protected:
	glm::vec3 m_pMin { FLT_MAX, FLT_MAX, FLT_MAX };
	glm::vec3 m_pMax { FLT_MIN, FLT_MIN, FLT_MIN };
};