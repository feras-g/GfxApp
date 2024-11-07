#include "AxisAlignedBoundingBox.h"

void AxisAlignedBoundingBox::set(glm::vec3 pMin, glm::vec3 pMax)
{
	m_pMin = pMin;
	m_pMax = pMax;
}

void AxisAlignedBoundingBox::transform(glm::mat4 m)
{
	m_pMin = m * glm::vec4(m_pMin, 1.0f);
	m_pMax = m * glm::vec4(m_pMax, 1.0f);
}
