#ifndef MESH_NODE_H
#define MESH_NODE_H

#include "IComponent.hpp"

struct Mesh;
struct Skin;

class MeshComponent : public IComponent
{
public:
	MeshComponent(Mesh* mesh, std::string name);

	virtual void Update(float deltaTimeMs, glm::mat4 worldTransform) final override;
	virtual void Draw(RenderBackend& renderBackend, glm::mat4 worldTransform, CommandBuffer& cmdBuffer, const RendererBase& renderer, const std::span<std::pair<uint32_t, DescriptorSet>>& descriptorSetIdPairs);

	void SetMesh(Mesh* mesh);
	void SetSkin(Skin* skin);
protected:
	Skin* m_pSkin = nullptr;
	Mesh* m_pMesh = nullptr;
};

#endif // !MESH_NODE_H