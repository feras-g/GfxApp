#include "DebugMeshes.hpp"
#include <Core/Graphics/VertexDesc.hpp>

static std::array<Vertex::PosNormalTexCoord, 36> cubeVertices
{
   Vertex::PosNormalTexCoord{{	1.0f, 1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},  // -X side
   Vertex::PosNormalTexCoord{{ -1.0f,-1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{ -1.0f, 1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{ -1.0f, 1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{ -1.0f, 1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{ -1.0f,-1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},

   Vertex::PosNormalTexCoord{{ -1.0f,-1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},  // -Z side
   Vertex::PosNormalTexCoord{{  1.0f, 1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{  1.0f,-1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{ -1.0f,-1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{ -1.0f, 1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{  1.0f, 1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},

   Vertex::PosNormalTexCoord{{ -1.0f,-1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},  // -Y side
   Vertex::PosNormalTexCoord{{  1.0f,-1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{  1.0f,-1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{ -1.0f,-1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{  1.0f,-1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{ -1.0f,-1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},

   Vertex::PosNormalTexCoord{{ -1.0f, 1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},  // +Y side
   Vertex::PosNormalTexCoord{{ -1.0f, 1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{  1.0f, 1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{ -1.0f, 1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{  1.0f, 1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{  1.0f, 1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},

   Vertex::PosNormalTexCoord{{  1.0f, 1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},  // +X side
   Vertex::PosNormalTexCoord{{  1.0f, 1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{  1.0f,-1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{  1.0f,-1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{  1.0f,-1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{  1.0f, 1.0f,-1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},

   Vertex::PosNormalTexCoord{{ -1.0f, 1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},  // +Z side
   Vertex::PosNormalTexCoord{{ -1.0f,-1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{  1.0f, 1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{ -1.0f,-1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{  1.0f,-1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
   Vertex::PosNormalTexCoord{{  1.0f, 1.0f, 1.0f, 1.0f }, {1.0f, 1.0f, 1.0f, 1.0f}, {}},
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
	renderBackend.draw(m_DebugMeshes[type].getVertexCount(), 0, m_DebugMeshes[type].getInstanceCount(), 0);
}

void DebugMeshes::createDebugMeshes(RenderBackend& renderBackend)
{
    m_DebugMeshes[DebugMeshType::CUBE].createFromData<Vertex::PosNormalTexCoord>(renderBackend, cubeVertices, {});
}
