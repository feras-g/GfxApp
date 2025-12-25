#ifndef FRAME_DATA_H
#define FRAME_DATA_H

#include "ShaderInclude/Frame.h"
#include "Graphics/Buffer.hpp"
#include "Graphics/DescriptorSet.hpp"

#include "glm/mat4x4.hpp"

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
