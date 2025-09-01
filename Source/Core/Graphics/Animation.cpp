#include "Animation.hpp"

#include <glm/gtc/type_ptr.hpp>

glm::vec4 AnimationSampler::Sample(float time, AnimationPathType pathType) const
{
	time = std::fmodf(time, keyframes.time.back());

	/* Find the keyframe interval surrounding the current time */
	for (int i = 1; i < keyframes.time.size(); i++)
	{
		if (time <= keyframes.time[i])
		{
			float alpha = (time - keyframes.time[i-1]) / (keyframes.time[i] - keyframes.time[i-1]);

			if (pathType == AnimationPathType::PATH_ROTATION)
			{
				glm::quat q1;
				q1.x = keyframes.value[i-1].x;
				q1.y = keyframes.value[i-1].y;
				q1.z = keyframes.value[i-1].z;
				q1.w = keyframes.value[i-1].w;

				glm::quat q2;
				q2.x = keyframes.value[i].x;
				q2.y = keyframes.value[i].y;
				q2.z = keyframes.value[i].z;
				q2.w = keyframes.value[i].w;

				glm::quat qres = glm::slerp(q1, q2, alpha);

				return glm::vec4(qres.x, qres.y, qres.z, qres.w);
			}
			else
			{
				return glm::mix(keyframes.value[i-1], keyframes.value[i], alpha);
			}
		}
	}
}

void AnimationData::Animate(float time)
{
	for (size_t channelIdx = 0; channelIdx < channels.size(); channelIdx++)
	{
		const AnimationChannel& channel = channels[channelIdx];
		
		const AnimationSampler& sampler = samplers[channel.samplerIndex];

		const glm::vec4 interpolatedValue = sampler.Sample(time, channel.pathType);

		if (channel.pathType == AnimationPathType::PATH_TRANSLATION)
		{
			channel.targetNode->SetLocalTranslation(interpolatedValue);
		}
		else if (channel.pathType == AnimationPathType::PATH_ROTATION)
		{
			channel.targetNode->SetLocalRotation(glm::make_quat(glm::value_ptr(interpolatedValue)));
		}
		else if (channel.pathType == AnimationPathType::PATH_SCALE)
		{
			channel.targetNode->SetLocalScale(interpolatedValue);
		}
	}

	/* SKINNING */
	//if (not m_Skins.empty())
	//{
	//	for (std::shared_ptr<SceneNode> node : m_Skins[0].jointNodes)
	//	{
	//		/*	To get the global transform of the current joint,
	//		 *  we first need to get the global transform of the parent,
	//		 *  then multiply it with the local transform of the current joint
	//		 */

	//		if (node != nullptr && node->m_Joint)
	//		{
	//			node->m_Joint->matrix = node->GetWorldTransform() * node->GetInverseBindMatrix();
	//		}
	//	}
	//}
}
