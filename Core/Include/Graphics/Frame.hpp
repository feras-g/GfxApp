#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_FRAME_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_FRAME_HPP

#include "Utils/Timer.hpp"
#include "ShaderInclude/FrameData.hpp"
#include "Graphics/GraphicsEnums.hpp"
#include "Graphics/RenderPass.hpp"
#include "Graphics/DescriptorSet.hpp"
#include "Buffer.hpp"

class RenderBackend;
class Camera;

struct FrameAttachments
{
	RenderPassAttachment color;
	RenderPassAttachment depth;
};

struct Frame
{
	struct FrameConfig
	{
		/* Dimensions of the final render attachment */
		uint32_t renderWidth;
		uint32_t renderHeight;
		Format colorAttachmentFormat;
		Format depthAttachmentFormat;
	} config;

	FrameAttachments attachments;

	FrameData data;
	DescriptorSet dataDescriptorSet;
	Buffer dataUniformBuffer;

	void Init(RenderBackend& renderBackend);
	void CreateResources(RenderBackend& renderBackend, FrameConfig& config);
	static DescriptorSetLayout const & GetOrCreateFrameDataDescriptorSetLayout(RenderBackend& renderBackend);

	/* Update the CPU and GPU buffers for the current frame's info */
	void UpdateData(const Camera& camera, float cpuDeltaTimeMs);
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_FRAME_HPP
