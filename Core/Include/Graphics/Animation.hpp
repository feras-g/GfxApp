#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_ANIMATION_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_ANIMATION_HPP

#include <memory>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "Scene/SceneNode.hpp"

struct Joint
{
	/*
	 *	Vertices are transformed into the joint's coordinate space (with an inverseBindMatrix) to make transforms more convenient, then,
	 *	the global transform of the joint is applied (Translation/Rotation).
	 *	The succession of transforming the vertex into the joint's coordinate space,
	 *	then applying joint's global transform is stored inside a single 4x4 matrix, the joint matrix.
	 */
	glm::mat4 matrix = glm::mat4(1.0f);
};

struct Skin
{
	std::vector<std::shared_ptr<SceneNode>> jointNodes;
	std::vector<glm::mat4> jointMatrices;
	std::vector<glm::mat4> inverseBindMatrices;
};

enum AnimationPathType { PATH_INVALID, PATH_TRANSLATION, PATH_ROTATION, PATH_SCALE, PATH_WEIGHTS, PATH_COUNT };
enum InterpolationType { INTERP_LINEAR, INTERP_STEP, INTERP_CUBIC_SPLINE, INTERP_COUNT };

struct AnimationChannel
{
	std::shared_ptr<SceneNode> targetNode = nullptr;
	int samplerIndex = -1;	/* Sampler index inside the animation data */
	AnimationPathType pathType = AnimationPathType::PATH_INVALID;
};

struct AnimationKeyframe
{
	/* Time in seconds, stored in strictly increasing values. */
	std::vector<float> time;
	std::vector<glm::vec4> value;
};

struct AnimationSampler
{
	InterpolationType interpolationType;
	AnimationKeyframe keyframes;

	glm::vec4 Sample(float time, AnimationPathType pathType) const;
};

struct AnimationClip
{
	std::string name;

	/*
	 *	Samplers only holds raw values : scalars (input time), vectors (output) and how to interpolate between them.
	 *	Animation channels give context about :
	 *		- The node affected by the sampler (target node)
	 *		- The animation path type : how to interpret the sampler output data (is this vec3 output value corresponding to a translation, rotation or scale ?)
	 */
	std::vector<AnimationChannel> channels;

	/*
	 *	Animation samplers hold input/output data and the type of interpolation between two outputs.
	 *	Input/Output data describe a keyframe, where "input" is the keyframe time and "output" is the value of the transformation applied at this time.
	 */
	std::vector<AnimationSampler> samplers;

	void Animate(float time);
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_ANIMATION_HPP
