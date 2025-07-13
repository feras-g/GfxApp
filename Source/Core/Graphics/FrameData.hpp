#ifndef FRAME_DATA_H
#define FRAME_DATA_H

#include <glm/mat4x4.hpp>
#include <Core/Graphics/ShaderDefinitions/Frame.h>
#include <Core/Graphics/Buffer.hpp>
#include <Core/Graphics/DescriptorSet.hpp>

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
