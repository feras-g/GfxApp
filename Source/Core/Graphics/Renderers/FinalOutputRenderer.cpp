#include "FinalOutputRenderer.hpp"

#include <Core/Graphics/RenderBackends/RenderBackend.h>
#include <Core/Graphics/CommonRendererResources.hpp>

void FinalOutputRenderer::Init(RenderBackend& renderBackend, const CommonRendererResources& commonRendererResources)
{
	m_RendererDesc.fragmentShader.debugName = "FS Fullscreen Triangle Texture";
	m_RendererDesc.fragmentShader.desc.shaderFilename = "TriangleFullscreenTexture.frag.hlsl";

	for (uint32_t i = 0; i < NUM_FRAMES_IN_FLIGHT; i++)
	{
		DescriptorSet finalBlitDescriptorSet;
		finalBlitDescriptorSet.debugName = "FinalOutputRenderer Descriptor Set";
		ImageDescriptor imageDescriptor{ commonRendererResources.offscreenColorAttachment[i].texture.GetGfxApiResourceHandle(), ImageLayout::SHADER_READ_ONLY, -1, 
			renderBackend.GetOrCreateSampler(SamplerType::CLAMP_LINEAR) };
		finalBlitDescriptorSet.addImageDescriptorBinding(DescriptorType::COMBINED_IMAGE_SAMPLER, ShaderStage::SHADER_STAGE_FRAGMENT, 1, { imageDescriptor });
		renderBackend.CreateDescriptorSet(finalBlitDescriptorSet);
		renderBackend.UpdateDescriptorSet(finalBlitDescriptorSet);
		m_RendererDesc.descriptorSets.push_back(finalBlitDescriptorSet);
	}

	m_FullscreenRenderer.Init(renderBackend, m_RendererDesc);
}

void FinalOutputRenderer::Render(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
	m_FullscreenRenderer.Render(renderBackend, cmdBuffer, m_RendererDesc.descriptorSets[renderBackend.GetCurrentFrameIndex()]);
}

