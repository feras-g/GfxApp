#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>
#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/Renderers/BaseRenderer.hpp>

enum class DebugMeshType { UNIT_CUBE, NDC_CUBE, SPHERE, COUNT };

class DebugLineRenderer
{
public:

	static void init(RenderBackend& renderBackend, std::span<DescriptorSetLayout> descriptorSetLayouts, const RenderPassAttachment& colorAttachment, const RenderPassAttachment& depthAttachment);
	static void draw(DebugMeshType type, glm::mat4 modelMatrix, glm::vec4 color, RenderBackend& renderBackend, CommandBuffer cmdBuffer);
	static Mesh& getMesh(DebugMeshType type) { return m_DebugMeshes[static_cast<size_t>(type)]; }
	static GraphicsPipeline& getGraphicsPipeline() { return m_GraphicsPipeline; }
protected:
	static inline std::array<Mesh, static_cast<size_t>(DebugMeshType::COUNT)> m_DebugMeshes;
	static void createDebugMeshes(RenderBackend& renderBackend);
	static void createGraphicsPipeline(RenderBackend& renderBackend, const RenderPassDesc& renderPassDesc, std::span<DescriptorSetLayout> descriptorSetLayouts);
	static void createRenderPass(RenderBackend& renderBackend);
	static void createShaders(RenderBackend& renderBackend);

	struct PushConstant
	{
		glm::mat4 modelMatrix;
		glm::vec4 color = { 1.0f, 0.0f, 1.0f, 1.0f };
	};

	static inline PushConstant m_PushConstant;
	static inline RenderPassAttachment m_ColorAttachment;
	static inline RenderPassAttachment m_DepthAttachment;
	static inline Shader m_VertexShader;
	static inline Shader m_FragmentShader;
	static inline ViewportDesc m_ViewportDesc;
	static inline Rect m_ScissorDesc;
	static inline RenderPassDesc m_RenderPassDesc;
	static inline GraphicsPipeline m_GraphicsPipeline;
};
