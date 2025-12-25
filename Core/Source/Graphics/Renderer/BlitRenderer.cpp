#include "Graphics/Renderer/BlitRenderer.hpp"

#include "Graphics/RenderBackend/RenderBackend.h"
#include "Graphics/CommonRendererResources.hpp"

void BlitRenderer::Init(RenderBackend& renderBackend, const CommonRendererResources& commonRendererResources)
{
	m_RendererResources.fragmentShader.debugName = "FS Fullscreen Triangle Texture";
	m_RendererResources.fragmentShader.desc.shaderFilename = "TriangleFullscreenTexture.frag.hlsl";

	for (uint32_t i = 0; i < NUM_FRAMES_IN_FLIGHT; i++)
	{
		DescriptorSet finalBlitDescriptorSet;
		finalBlitDescriptorSet.debugName = "FinalBlitRenderer Descriptor Set";
		ImageDescriptor imageDescriptor{ commonRendererResources.offscreenColorAttachment[i].texture.GetGfxApiResourceHandle(), ImageLayout::SHADER_READ_ONLY, -1, 
			renderBackend.GetOrCreateSampler(SamplerType::CLAMP_NEAREST) };
		finalBlitDescriptorSet.addImageDescriptorBinding(DescriptorType::COMBINED_IMAGE_SAMPLER, ShaderStage::SHADER_STAGE_FRAGMENT, 1, { imageDescriptor });
		renderBackend.CreateDescriptorSet(finalBlitDescriptorSet);
		renderBackend.UpdateDescriptorSet(finalBlitDescriptorSet);
		m_RendererResources.descriptorSets.push_back(finalBlitDescriptorSet);
	}

	m_FullscreenRenderer.Init(renderBackend, m_RendererResources);
}

void BlitRenderer::Render(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
	m_FullscreenRenderer.Render(renderBackend, cmdBuffer, m_RendererResources.descriptorSets[renderBackend.GetCurrentFrameIndex()]);
}

