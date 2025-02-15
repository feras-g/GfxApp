#ifndef FRAME_DATA_H
#define FRAME_DATA_H

#include <glm/mat4x4.hpp>
#include <Core/Graphics/GraphicsResources.hpp>

struct FrameData
{
	struct CPUData
	{
		glm::mat4 viewProjection;
		glm::mat4 viewInv;
		glm::mat4 projectionInv;
		float dt;	/* CPU delta time between two frames in seconds */
	} CPUData;

	struct GPUData
	{
		Buffer uniformBuffer;
	} GPUData;


	DescriptorSet descriptorSet;
};

#endif // !FRAME_DATA_H
