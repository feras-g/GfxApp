#include "DebugMeshes.hpp"
#include <Core/Graphics/VertexDesc.hpp>

/* Vertices and Line list for a Unit Cube */

struct UnitCube
{
    static inline std::array<Vertex_PosOnly::Element, 8> vertices
    {
        // Top face
        Vertex_PosOnly::Element{ {-0.5f, -0.5f, -0.5f, 1.0f} },  // Back-left
        Vertex_PosOnly::Element{ { 0.5f, -0.5f, -0.5f, 1.0f} },  // Back-right
        Vertex_PosOnly::Element{ {-0.5f, -0.5f,  0.5f, 1.0f} },  // Front-left
        Vertex_PosOnly::Element{ { 0.5f, -0.5f,  0.5f, 1.0f} },  // Front-right

        // Bottom face
        Vertex_PosOnly::Element{ {-0.5f, 0.5f, -0.5f, 1.0f} }, // Back-left
        Vertex_PosOnly::Element{ { 0.5f, 0.5f, -0.5f, 1.0f} }, // Back-right
        Vertex_PosOnly::Element{ {-0.5f, 0.5f,  0.5f, 1.0f} }, // Front-left
        Vertex_PosOnly::Element{ { 0.5f, 0.5f,  0.5f, 1.0f} }, // Front-right
    };

    static inline std::array<uint32_t, 24> lineList
    {
        // Top face
        0, 1,
        1, 3,
        3, 2,
        2, 0,
        // Bottom face
        4, 5,
        5, 7,
        7, 6,
        6, 4,
        // Edges connecting top and bottom face
        0, 4,
        1, 5,
        2, 6,
        3, 7,
    };
};

void DebugMeshes::init(RenderBackend& renderBackend)
{
	createDebugMeshes(renderBackend);
	m_bInitialized = true;
}

void DebugMeshes::addDebugCube(const glm::mat4& model)
{
	m_DebugMeshes[DebugMeshType::CUBE].addInstance(model);
}

void DebugMeshes::draw(DebugMeshType type, RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
	renderBackend.setPolygonMode(PolygonMode::LINE);
	renderBackend.bindVertexBuffer(cmdBuffer, m_DebugMeshes[type].getVertexBuffer());
    renderBackend.bindIndexBuffer(cmdBuffer, m_DebugMeshes[type].getIndexBuffer());
	renderBackend.drawIndexed(m_DebugMeshes[type].getIndexCount(), m_DebugMeshes[type].getInstanceCount(), 0, 1);
}

void DebugMeshes::createDebugMeshes(RenderBackend& renderBackend)
{
    static constexpr int maxCubeInstances = 512*512;
    m_DebugMeshes[DebugMeshType::CUBE] = Mesh(maxCubeInstances);
    m_DebugMeshes[DebugMeshType::CUBE].createFromData<Vertex_PosOnly::Element>(renderBackend, UnitCube::vertices, UnitCube::lineList, {});
}

void DebugLineRenderer::init(RenderBackend& renderBackend, std::span<DescriptorSetLayout> descriptorSetLayouts, const RenderPassAttachment& colorAttachment, const RenderPassAttachment& depthAttachment)
{
    m_ColorAttachment = colorAttachment;
    m_DepthAttachment = depthAttachment;

    m_ColorAttachment.loadOp = RenderPassAttachment::LoadOp::LOAD;
    m_DepthAttachment.loadOp = RenderPassAttachment::LoadOp::LOAD;

    m_ViewportDesc.width = m_ScissorDesc.width = m_ColorAttachment.texture.desc.width;
    m_ViewportDesc.height = m_ScissorDesc.height = m_ColorAttachment.texture.desc.height;

    createRenderPass(renderBackend);
    createShaders(renderBackend);
    createGraphicsPipeline(renderBackend, m_RenderPassDesc, descriptorSetLayouts);
}

void DebugLineRenderer::beginRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
    renderBackend.setViewports(1, &m_ViewportDesc);
    renderBackend.setScissors(1, &m_ScissorDesc);
    RenderPassAttachment attachments[2] = { m_ColorAttachment, m_DepthAttachment };
    renderBackend.beginRenderPass(attachments);
    m_bRenderPassStarted = true;
}

void DebugLineRenderer::endRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
    renderBackend.endRenderPass();
    m_bRenderPassStarted = false;
}

void DebugLineRenderer::destroy()
{

}

void DebugLineRenderer::createGraphicsPipeline(RenderBackend& renderBackend, const RenderPassDesc& renderPassDesc, std::span<DescriptorSetLayout> descriptorSetLayouts)
{
    m_GraphicsPipeline.desc.VS = m_VertexShader.gfxApiResourceHandle;
    m_GraphicsPipeline.desc.FS = m_FragmentShader.gfxApiResourceHandle;
    m_GraphicsPipeline.desc.descriptorSetLayouts.assign(descriptorSetLayouts.begin(), descriptorSetLayouts.end());
    m_GraphicsPipeline.desc.primitiveTopology = PrimitiveTopology::LINE_LIST;
    m_GraphicsPipeline.desc.vertexInputState.vertexBindings = Vertex_PosOnly::bindings;
    m_GraphicsPipeline.desc.vertexInputState.vertexAttributes = Vertex_PosOnly::attributes;

    renderBackend.createGraphicsPipeline(m_GraphicsPipeline, renderPassDesc);

    m_bGraphicsPipelineCreated = true;
}

void DebugLineRenderer::createRenderPass(RenderBackend& renderBackend)
{
    m_RenderPassDesc.colorFormats = { m_ColorAttachment.texture.desc.format };
    m_RenderPassDesc.depthStencilFormat = { m_DepthAttachment.texture.desc.format };
    m_bRenderPassCreated = true;
}

void DebugLineRenderer::createShaders(RenderBackend& renderBackend)
{
    m_VertexShader.desc.shaderFilename = "VertexPosOnly.vert.hlsl";
    m_VertexShader.desc.stage = ShaderStage::SHADER_STAGE_VERTEX;
    renderBackend.createShader(m_VertexShader);

    m_FragmentShader.desc.shaderFilename = "SolidColor.frag.hlsl";
    m_FragmentShader.desc.stage = ShaderStage::SHADER_STAGE_FRAGMENT;
    renderBackend.createShader(m_FragmentShader);
    m_bShadersCreated = true;
}
