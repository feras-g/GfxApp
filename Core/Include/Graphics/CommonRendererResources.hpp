#pragma once

#include "Utils/Timer.h"
#include "Graphics/FrameData.hpp"
#include "Graphics/GraphicsEnums.hpp"
#include "Graphics/RenderPass.hpp"
#include "Graphics/DescriptorSet.hpp"
#include "Graphics/RenderBackend/RenderBackendConstants.hpp"

#include <array>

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