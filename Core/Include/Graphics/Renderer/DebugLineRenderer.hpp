#pragma once

#include "Graphics/Mesh.h"
#include "Graphics/RenderBackend/RenderBackend.h"
#include "Graphics/Renderer/RendererBase.hpp"

#include <glm/glm/glm.hpp>

class DebugLineRenderer : public RendererBase
{
public:
	virtual void Init(RenderBackend& renderBackend, const RendererAttachments& rendererAttachments) final override;
	void DrawAxisAlignedBoundingBox(glm::vec3 center, glm::vec3 extent, glm::vec3 color);
protected:
	Mesh m_MeshAxisAlignedBoundingBox;
	RendererResources m_RendererResources;
	void CreateShaders(RenderBackend& renderBackend) final override;
	void CreatePipelines(RenderBackend& renderBackend) final override;
};
