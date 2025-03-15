#ifndef FRAME_DATA_H
#define FRAME_DATA_H

#include <glm/mat4x4.hpp>
#include <Core/Graphics/GraphicsResources.hpp>
#include <Core/Graphics/ShaderDefinitions/Frame.h>

struct FrameData
{
	struct CPUData
	{
		FrameInfo data;
	} CPU;

	Buffer uniformBuffer;

	DescriptorSet descriptorSet;
};

#endif // !FRAME_DATA_H
