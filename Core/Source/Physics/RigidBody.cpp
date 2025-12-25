#include "Physics/RigidBody.hpp"

glm::vec3 RigidBody::localToWorldPos(glm::vec3 localPos)
{
	return centerOfMass.pos + q * localPos;
}

glm::vec3 RigidBody::worldToLocalPos(glm::vec3 worldPos)
{
	return glm::inverse(q) * (worldPos - centerOfMass.pos);
}

void RigidBody::integrate(float dt, float gravity)
{
}
