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

    static inline std::array<uint32_t, 24> indices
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

struct NDCCube
{
    static inline std::array<Vertex_PosOnly::Element, 8> vertices
    {
        // Top face
        Vertex_PosOnly::Element{ {-1.0f, -1.0f, -1.0f, 1.0f} },  // Back-left
        Vertex_PosOnly::Element{ { 1.0f, -1.0f, -1.0f, 1.0f} },  // Back-right
        Vertex_PosOnly::Element{ {-1.0f, -1.0f,  1.0f, 1.0f} },  // Front-left
        Vertex_PosOnly::Element{ { 1.0f, -1.0f,  1.0f, 1.0f} },  // Front-right

        // Bottom face
        Vertex_PosOnly::Element{ {-1.0f, 1.0f, -1.0f, 1.0f} }, // Back-left
        Vertex_PosOnly::Element{ { 1.0f, 1.0f, -1.0f, 1.0f} }, // Back-right
        Vertex_PosOnly::Element{ {-1.0f, 1.0f,  1.0f, 1.0f} }, // Front-left
        Vertex_PosOnly::Element{ { 1.0f, 1.0f,  1.0f, 1.0f} }, // Front-right
    };

    static inline std::array<uint32_t, 24> indices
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

void DebugLineRenderer::draw(DebugMeshType type, glm::mat4 modelMatrix, glm::vec4 color, RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
    const size_t typeIdx = static_cast<size_t>(type);
	renderBackend.setPolygonMode(cmdBuffer, PolygonMode::LINE);
	renderBackend.bindVertexBuffer(cmdBuffer, m_DebugMeshes[typeIdx].getVertexBuffer());
    renderBackend.bindIndexBuffer(cmdBuffer, m_DebugMeshes[typeIdx].getIndexBuffer());

    m_PushConstant.color = color;
    m_PushConstant.modelMatrix = modelMatrix;
    renderBackend.pushConstants(cmdBuffer, m_GraphicsPipeline, ShaderStage(int(ShaderStage::SHADER_STAGE_VERTEX) | int(ShaderStage::SHADER_STAGE_FRAGMENT)), 0, sizeof(m_PushConstant), &m_PushConstant);
    renderBackend.drawIndexed(m_DebugMeshes[typeIdx].getIndexCount(), m_DebugMeshes[typeIdx].getInstanceCount(), 0, 1);
}

void DebugLineRenderer::createDebugMeshes(RenderBackend& renderBackend)
{
    static constexpr int maxInstances = 4096;

    m_DebugMeshes[static_cast<size_t>(DebugMeshType::UNIT_CUBE)] = Mesh(maxInstances);
    m_DebugMeshes[static_cast<size_t>(DebugMeshType::UNIT_CUBE)].createFromData<Vertex_PosOnly::Element>(renderBackend, UnitCube::vertices, UnitCube::indices, {});

    m_DebugMeshes[static_cast<size_t>(DebugMeshType::NDC_CUBE)] = Mesh(maxInstances);
    m_DebugMeshes[static_cast<size_t>(DebugMeshType::NDC_CUBE)].createFromData<Vertex_PosOnly::Element>(renderBackend, NDCCube::vertices, NDCCube::indices, {});
}

void DebugLineRenderer::init(RenderBackend& renderBackend, std::span<DescriptorSetLayout> descriptorSetLayouts, const RenderPassAttachment& colorAttachment, const RenderPassAttachment& depthAttachment)
{
    m_ColorAttachment = colorAttachment;
    m_DepthAttachment = depthAttachment;

    m_ColorAttachment.loadOp = RenderPassAttachment::LoadOp::LOAD;
    m_DepthAttachment.loadOp = RenderPassAttachment::LoadOp::LOAD;

    m_ViewportDesc.width = m_ScissorDesc.width = m_ColorAttachment.texture.desc.width;
    m_ViewportDesc.height = m_ScissorDesc.height = m_ColorAttachment.texture.desc.height;

    createDebugMeshes(renderBackend);
    createRenderPass(renderBackend);
    createShaders(renderBackend);
    createGraphicsPipeline(renderBackend, m_RenderPassDesc, descriptorSetLayouts);
}

void DebugLineRenderer::createGraphicsPipeline(RenderBackend& renderBackend, const RenderPassDesc& renderPassDesc, std::span<DescriptorSetLayout> descriptorSetLayouts)
{
    m_GraphicsPipeline.desc.VS = m_VertexShader.gfxApiResourceHandle;
    m_GraphicsPipeline.desc.FS = m_FragmentShader.gfxApiResourceHandle;
    m_GraphicsPipeline.desc.descriptorSetLayouts.assign(descriptorSetLayouts.begin(), descriptorSetLayouts.end());
    m_GraphicsPipeline.desc.primitiveTopology = PrimitiveTopology::LINE_LIST;
    m_GraphicsPipeline.desc.vertexInputState.vertexBindings = Vertex_PosOnly::bindings;
    m_GraphicsPipeline.desc.vertexInputState.vertexAttributes = Vertex_PosOnly::attributes;
    m_GraphicsPipeline.desc.pushConstantRanges.push_back({ 0, sizeof(PushConstant), ShaderStage(int(ShaderStage::SHADER_STAGE_VERTEX) | int(ShaderStage::SHADER_STAGE_FRAGMENT)) });
    renderBackend.createGraphicsPipeline(m_GraphicsPipeline, renderPassDesc);
}

void DebugLineRenderer::createRenderPass(RenderBackend& renderBackend)
{
    m_RenderPassDesc.colorFormats = { m_ColorAttachment.texture.desc.format };
    m_RenderPassDesc.depthStencilFormat = { m_DepthAttachment.texture.desc.format };
}

void DebugLineRenderer::createShaders(RenderBackend& renderBackend)
{
    m_VertexShader.desc.shaderFilename = "DebugMesh.vert.hlsl";
    m_VertexShader.desc.stage = ShaderStage::SHADER_STAGE_VERTEX;
    renderBackend.createShader(m_VertexShader);

    m_FragmentShader.desc.shaderFilename = "DebugMesh.frag.hlsl";
    m_FragmentShader.desc.stage = ShaderStage::SHADER_STAGE_FRAGMENT;
    renderBackend.createShader(m_FragmentShader);
}
