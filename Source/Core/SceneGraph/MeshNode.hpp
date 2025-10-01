#ifndef MESH_NODE_H
#define MESH_NODE_H

#include "SceneNode.hpp"

struct Mesh;
struct Skin;

class MeshNode : public SceneNode
{
public:
	MeshNode(Mesh* mesh, std::string name);

	virtual void Update(float deltaTimeMs) final override;
	virtual void Draw(RenderBackend& renderBackend, CommandBuffer& cmdBuffer, const RendererBase& renderer, const std::span<std::pair<uint32_t, DescriptorSet>>& descriptorSetIdPairs) final override;

	void SetMesh(Mesh* mesh);
	void SetSkin(Skin* skin);
protected:
	Skin* m_pSkin = nullptr;
	Mesh* m_pMesh = nullptr;
};

#endif // !MESH_NODE_H