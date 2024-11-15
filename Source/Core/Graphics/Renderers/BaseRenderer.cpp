#include <Core/Graphics/Renderers/BaseRenderer.hpp>

void BaseRenderer::bindPipeline(RenderBackend& renderBackend, CommandBuffer cmdBuffer) const
{
	ENGINE_ASSERT(m_bGraphicsPipelineCreated);
	renderBackend.bindPipeline(cmdBuffer, m_GraphicsPipeline);
}
