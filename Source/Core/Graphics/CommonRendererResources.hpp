#pragma once

#include <Core/Camera/Camera.h>
#include <Core/Graphics/GraphicsResources.hpp>
#include <Core/Graphics/FrameData.hpp>
#include <Core/Util/Timer.h>

struct CommonRenderResources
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

	std::array<RenderPassAttachment, RenderBackend::NUM_FRAMES_IN_FLIGHT> offscreenColorAttachment;
	std::array<RenderPassAttachment, RenderBackend::NUM_FRAMES_IN_FLIGHT> offscreenDepthAttachment;

	Camera* pActiveCamera = nullptr;

	/* Contains data that is uniform in a given frame (camera, time) */
	DescriptorSetLayout perFrameDataDescriptorLayout;
	std::array<FrameData, RenderBackend::NUM_FRAMES_IN_FLIGHT> perFrameData;

	void create(RenderBackend& renderBackend, Config& config);
	void initWithDefaultConfig(RenderBackend& renderBackend);

	/* Update the CPU and GPU buffers for the current frame's info */
	void updateFrameData(bool canUpdate, float deltaTimeMs);
};