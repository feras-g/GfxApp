#pragma once

#include <glm/glm/vec3.hpp>

struct Particle
{
	glm::vec3 pos;
	float mass = 1.0f;	 
	glm::vec3 linearVelocity; // linear velocity
};