#include "Animation.hpp"

glm::vec4 AnimationSampler::Sample(float time, AnimationPathType pathType) const
{
	time = std::fmodf(time, keyframes.time.back());

	static int currentIndex = 0;

	///* Find the keyframe interval surrounding the current time */
	//for (int i = 0; i < keyframes.time.size() - 1; i++)
	//{
	//	if (time < keyframes.time[i + 1])
	//	{
	//		currentIndex = i;
	//	}
	//	
	//	if (currentIndex + 1 >= keyframes.time.size())
	//	{
	//		currentIndex = 0;
	//	}
	//}

	while (currentIndex + 1 < keyframes.time.size() && time > keyframes.time[currentIndex + 1])
	{
		currentIndex = currentIndex + 1;
	}

	if (currentIndex + 1 >= keyframes.time.size())
	{
		currentIndex = 0;
	}

	float alpha = (time - keyframes.time[currentIndex]) / (keyframes.time[currentIndex + 1] - keyframes.time[currentIndex]);

	if (pathType == AnimationPathType::PATH_ROTATION)
	{
		glm::quat q1;
		q1.x = keyframes.value[currentIndex].x;
		q1.y = keyframes.value[currentIndex].y;
		q1.z = keyframes.value[currentIndex].z;
		q1.w = keyframes.value[currentIndex].w;

		glm::quat q2;
		q2.x = keyframes.value[currentIndex + 1].x;
		q2.y = keyframes.value[currentIndex + 1].y;
		q2.z = keyframes.value[currentIndex + 1].z;
		q2.w = keyframes.value[currentIndex + 1].w;

		glm::quat qres = glm::slerp(q1, q2, alpha);

		return glm::vec4(qres.x, qres.y, qres.z, qres.w);
	}
	else
	{
		return glm::mix(keyframes.value[currentIndex], keyframes.value[currentIndex + 1], alpha);
	}
}
