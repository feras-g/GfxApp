#pragma once

#include <glm/mat4x4.hpp>
#include <Core/Graphics/Mesh.h>

class DebugMeshes
{
public:
	enum DebugMeshType { CUBE, SPHERE, COUNT };

	static void init(RenderBackend& renderBackend);
	static void addDebugCube(const glm::mat4& model);
	static void draw(DebugMeshType type, RenderBackend& renderBackend, CommandBuffer cmdBuffer);
	static Mesh& getMesh(DebugMeshType type) { ENGINE_ASSERT(m_bInitialized);  return m_DebugMeshes[type]; }
protected:
	static inline bool m_bInitialized = false;
	static inline std::array<Mesh, DebugMeshType::COUNT> m_DebugMeshes;
	static void createDebugMeshes(RenderBackend& renderBackend);
};