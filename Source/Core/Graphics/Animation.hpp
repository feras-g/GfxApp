#pragma once

#include <memory>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include <Core/SceneGraph/SceneNode.hpp>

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

	int lastKeyframeIndex = 0;

	glm::vec4 sample(float time, AnimationPathType pathType) const
	{
		time = std::fmodf(time, keyframes.time.back());

		/* Find the keyframe interval surrounding the current time */
		for (int i = 0; i < keyframes.time.size() - 1; i++)
		{
			if (time < keyframes.time[i + 1])
			{
				float alpha = (time - keyframes.time[i]) / (keyframes.time[i + 1] - keyframes.time[i]);

				if (pathType == AnimationPathType::PATH_ROTATION)
				{
					glm::quat q1;
					q1.x = keyframes.value[i].x;
					q1.y = keyframes.value[i].y;
					q1.z = keyframes.value[i].z;
					q1.w = keyframes.value[i].w;

					glm::quat q2;
					q2.x = keyframes.value[i + 1].x;
					q2.y = keyframes.value[i + 1].y;
					q2.z = keyframes.value[i + 1].z;
					q2.w = keyframes.value[i + 1].w;

					glm::quat qres = glm::slerp(q1, q2, alpha);

					return glm::vec4(qres.x, qres.y, qres.z, qres.w);
				}
				else
				{
					return glm::mix(keyframes.value[i], keyframes.value[i + 1], alpha);
				}
			}
		}

		return glm::vec4(0);
	}
};

struct AnimationData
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
};