#pragma once

#include <vector>
#include <string>

#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/GraphicsResources.hpp>
#include <Core/Graphics/ShaderDefinitions/Material.h>
#include <Core/Graphics/Animation.hpp>
#include <Core/Graphics/LightingManager.hpp>

class Model
{
public:
	friend class GLTFImporter;

	bool LoadFromFile(RenderBackend& renderBackend, std::string filename);

public:
	std::vector<std::shared_ptr<SceneNode>>& GetRootNodes() { return m_RootNodes; }
	LightingManager& GetLigthtingManager() { return m_LightingManager; }
	static DescriptorSetLayout& GetOrCreateSkinnedMeshDescriptorSetLayout(RenderBackend& renderBackend);
	void CreateSkinnedMeshDescriptorSet(RenderBackend& renderBackend);
private:

	/* Geometry */
	std::vector<Mesh> m_Meshes;
	std::vector<Material> m_Materials;
	std::vector<Texture> m_Textures;
	std::vector<AABB> m_BoundingBoxes;

	/* Nodes */
	std::vector<std::shared_ptr<SceneNode>> m_RootNodes;
	std::vector<std::shared_ptr<SceneNode>> m_Nodes;

	/* Animation */
	std::vector<AnimationData> m_Animations;
	std::vector<Joint> m_Joints;
	std::vector<Skin> m_Skins;

	/* Lighting */
	LightingManager m_LightingManager;

	/* Misc */
	std::vector<std::string> m_MaterialNames;

	Buffer m_MeshSkeletonGPUBuffer;
	DescriptorSet m_JointsDescriptorSet;

	Buffer m_MaterialsGPUBuffer;

	void CreateDescriptorSet(RenderBackend& renderBackend);

	/*
	 *	0 : Material Buffer 
	 *  1 : Bindless Textures Descriptor Array
	 */
	static inline DescriptorSetLayout m_DescriptorSetLayout;

	DescriptorSet m_DescriptorSet;
};