#pragma once

#include <glm/mat4x4.hpp>
#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/Renderers/BaseRenderer.hpp>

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

	Shader m_VertexShader;
};

class DebugLineRenderer : public BaseRenderer
{
public:
	virtual void init(RenderBackend& renderBackend, std::span<DescriptorSetLayout> descriptorSetLayouts, const RenderPassAttachment& colorAttachment, const RenderPassAttachment& depthAttachment);
	virtual void beginRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer);
	virtual void endRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer);
	virtual void destroy();
protected:
	// GraphicsPipeline m_GraphicsPipeline;
	virtual void createGraphicsPipeline(RenderBackend& renderBackend, const RenderPassDesc& renderPassDesc, std::span<DescriptorSetLayout> descriptorSetLayouts) final override;

	//ViewportDesc m_ViewportDesc;
	//Rect m_ScissorDesc;
	//RenderPassDesc m_RenderPassDesc;
	virtual void createRenderPass(RenderBackend& renderBackend) final override;

	RenderPassAttachment m_ColorAttachment;
	RenderPassAttachment m_DepthAttachment;

	//Shader m_VertexShader;
	//Shader m_FragmentsShader;
	virtual void createShaders(RenderBackend& renderBackend) final override;
};