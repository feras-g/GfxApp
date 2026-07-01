#ifndef GFXAPP_CORE_INCLUDE_SCENE_MESHCOMPONENT_HPP
#define GFXAPP_CORE_INCLUDE_SCENE_MESHCOMPONENT_HPP

#ifndef MESH_NODE_H
#define MESH_NODE_H

#include "IComponent.hpp"

class Mesh;
struct Skin;

class MeshComponent : public IComponent
{
public:
	MeshComponent(Mesh* mesh, std::string name, SceneNode* ownerNode);

	void Update(float deltaTimeMs) final override;
	void Draw(RenderBackend& renderBackend, CommandBuffer& cmdBuffer, const RendererBase& renderer, const std::span<std::pair<uint32_t, DescriptorSet>>& descriptorSetIdPairs);

	void SetMesh(Mesh* mesh);
	void SetSkin(Skin* skin);
protected:
	Skin* m_pSkin = nullptr;
	Mesh* m_pMesh = nullptr;
};

#endif // !MESH_NODE_H
#endif  // GFXAPP_CORE_INCLUDE_SCENE_MESHCOMPONENT_HPP