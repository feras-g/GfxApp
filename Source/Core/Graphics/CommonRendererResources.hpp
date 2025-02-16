#pragma once

#include <Core/Camera.h>
#include <Core/Graphics/GraphicsResources.hpp>
#include <Core/Graphics/FrameData.hpp>
#include <Core/Util/Timer.h>

struct CommonRenderResources
{
	struct Config
	{
		/* Dimensions of the final render attachment */
		uint32_t width;
		uint32_t height;
		Format offscreenColorAttachmentFormat;
		Format offscreenDepthAttachmentFormat;
		Camera* pActiveCamera = nullptr;
	};

	RenderPassAttachment offscreenColorAttachment;
	RenderPassAttachment offscreenDepthAttachment;

	Camera* pActiveCamera = nullptr;

	/* Contains data that is uniform in a given frame (camera, time) */
	std::array<FrameData, RenderBackend::NUM_FRAMES_IN_FLIGHT> perFrameData;

	DescriptorSetLayout perFrameDataDescriptorLayout;

	void create(RenderBackend& renderBackend, Config& config);

	/* Update the CPU and GPU buffers for the current frame's info */
	void updateFrameData();

	RenderBackend* pRenderBackend = nullptr;
};