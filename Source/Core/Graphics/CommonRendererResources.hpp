#pragma once

#include <array>

#include <Core/Graphics/FrameData.hpp>
#include <Core/Util/Timer.h>
#include <Core/Graphics/GraphicsEnums.hpp>
#include <Core/Graphics/RenderPass.hpp>
#include <Core/Graphics/DescriptorSet.hpp>
#include <Core/Graphics/RenderBackends/RenderBackendConstants.hpp>

class RenderBackend;
class Camera;

struct CommonRendererResources
{
	RenderBackend* pRenderBackend = nullptr;

	struct Config
	{
		/* Dimensions of the final render attachment */
		uint32_t renderWidth;
		uint32_t renderHeight;
		Format colorAttachmentFormat;
		Format depthAttachmentFormat;
		Camera* pActiveCamera = nullptr;
	};

	std::array<RenderPassAttachment, NUM_FRAMES_IN_FLIGHT> offscreenColorAttachment;
	std::array<RenderPassAttachment, NUM_FRAMES_IN_FLIGHT> offscreenDepthAttachment;

	Camera* pActiveCamera = nullptr;

	/* Contains data that is uniform in a given frame (camera, time) */
	DescriptorSetLayout perFrameDataDescriptorLayout;
	std::array<FrameData, NUM_FRAMES_IN_FLIGHT> perFrameData;

	void create(RenderBackend& renderBackend, Config& config);
	void initWithDefaultConfig(RenderBackend& renderBackend);

	/* Update the CPU and GPU buffers for the current frame's info */
	void UpdateFrameData(float deltaTimeMs);
};