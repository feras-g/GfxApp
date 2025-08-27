#pragma once

#include <vector>
#include <string>
#include <memory>

#include <Core/Graphics/Animation.hpp>
#include <Core/Graphics/ShaderDefinitions/Material.h>
#include <Core/Graphics/Texture.hpp>
#include <Core/Graphics/Mesh.h>

class RenderBackend;
class SceneNode;

struct DescriptorSetLayout;
struct Material;
struct Texture;
struct AABB;
struct AnimationData;
struct Joint;
struct Buffer;
class DescriptorSet;

class LightingManager;
class Mesh;
class Scene;

class Model
{
public:
	friend class GLTFImporter;

	Model(const char* name);

	bool LoadFromFile(RenderBackend& renderBackend, Scene& scene, std::string filename);

	void Animate(size_t animationClipIndex);

	bool IsSkinned() { return not m_Skins.empty(); }

	void SetRootNode(std::shared_ptr<SceneNode> rootNode) { m_RootNode = rootNode; }

	std::vector<Mesh> GetMeshes() { return m_Meshes; }

public:
	std::shared_ptr<SceneNode> GetRootNode() { return m_RootNode; }

	static DescriptorSetLayout& GetOrCreateSkinnedMeshDescriptorSetLayout(RenderBackend& renderBackend);
	void CreateSkinnedMeshDescriptorSet(RenderBackend& renderBackend);
private:

	/* Geometry */
	std::vector<Mesh> m_Meshes;
	std::vector<Material> m_Materials;
	std::vector<Texture> m_Textures;
	std::vector<AABB> m_BoundingBoxes;

	/* Nodes */
	std::shared_ptr<SceneNode> m_RootNode;

	/* Animation */
	std::vector<AnimationData> m_Animations;
	std::vector<Joint> m_Joints;
	std::vector<Skin> m_Skins;

	/* Misc */
	std::vector<std::string> m_MaterialNames;

	std::unique_ptr<Buffer> m_MeshSkeletonGPUBuffer;
	std::unique_ptr<DescriptorSet> m_JointsDescriptorSet;

	std::unique_ptr<Buffer> m_MaterialsGPUBuffer;

	void CreateDescriptorSet(RenderBackend& renderBackend);

	/*
	 *	0 : Material Buffer 
	 *  1 : Bindless Textures Descriptor Array
	 */
	static inline std::unique_ptr<DescriptorSetLayout> m_DescriptorSetLayout;

	std::unique_ptr<DescriptorSet> m_DescriptorSet;
};