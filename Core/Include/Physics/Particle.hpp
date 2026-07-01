#ifndef GFXAPP_CORE_INCLUDE_PHYSICS_PARTICLE_HPP
#define GFXAPP_CORE_INCLUDE_PHYSICS_PARTICLE_HPP

#include <glm/glm/vec3.hpp>

struct Particle
{
	glm::vec3 pos;
	float mass = 1.0f;	 
	glm::vec3 linearVelocity; // linear velocity
};

#endif  // GFXAPP_CORE_INCLUDE_PHYSICS_PARTICLE_HPP
