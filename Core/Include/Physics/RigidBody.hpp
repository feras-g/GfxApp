#ifndef GFXAPP_CORE_INCLUDE_PHYSICS_RIGIDBODY_HPP
#define GFXAPP_CORE_INCLUDE_PHYSICS_RIGIDBODY_HPP

#include "Physics/Particle.hpp"

#include <glm/glm/gtc/quaternion.hpp>

/*
	Rigid body simulation using position based dynamics
*/

class RigidBody
{
public:
	/*
	 *	Transforms a position in the local frame of the rigid body to a position in the global frame of the rigid body
	 *	Local frame : rigid body's center of mass is at (0,0,0).
	 */
	glm::vec3 localToWorldPos(glm::vec3 localPos);

	/*
	 *	Transforms a position in the global frame of the rigid body to a position in the local frame of the rigid body
	 */
	glm::vec3 worldToLocalPos(glm::vec3 worldPos);

	/*
	 *	PBD Integration
	 *
	 *	Integrate over a timestep dt the :
	 *		- linear motion : center of mass position and velocity,
	 *		- angular motion : orientation and angular velocity
	 */
	void integrate(float dt, float gravity);

protected:
	/* We can consider that the center of mass of a rigid body acts as a particle */
	Particle centerOfMass;

	glm::quat q;  // orientation q
	glm::mat3x3 t; // moment of inertia tau
	
	/*
	 *	Angular velocity
	 *	Length gives us the rigid body's speed in angle per second
	 *	Direction gives us the rigid body's axis of rotation
	 */
	glm::vec3 w; // angular velocity
};


#endif  // GFXAPP_CORE_INCLUDE_PHYSICS_RIGIDBODY_HPP
