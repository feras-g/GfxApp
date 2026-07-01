#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_MODEL_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_MODEL_HPP

#include "Graphics/Animation.hpp"
#include "ShaderInclude/Material.hpp"
#include "Graphics/Texture.hpp"
#include "Graphics/Mesh.hpp"

#include <vector>
#include <string>
#include <memory>

class RenderBackend;
class SceneNode;

struct DescriptorSetLayout;
struct Material;
struct Texture;
struct AABB;
struct AnimationClip;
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

	void Animate(size_t animationClipIndex, float time);

	bool IsSkinned() { return not m_Skins.empty(); }

	void SetRootNode(std::shared_ptr<SceneNode> rootNode) { m_RootNode = rootNode; }

	std::vector<Mesh> GetMeshes() { return m_Meshes; }

public:
	std::shared_ptr<SceneNode> GetRootNode() { return m_RootNode; }
private:

	/* Geometry */
	std::vector<Mesh> m_Meshes;
	std::vector<Material> m_Materials;
	std::vector<Texture> m_Textures;
	std::vector<AABB> m_BoundingBoxes;

	/* Nodes */
	std::shared_ptr<SceneNode> m_RootNode;

	/* Animation */
	std::vector<AnimationClip> m_Animations;
	std::vector<Skin> m_Skins;

	/* Misc */
	std::vector<std::string> m_MaterialNames;

	std::unique_ptr<Buffer> m_MaterialsGPUBuffer;

	void CreateDescriptorSet(RenderBackend& renderBackend);

	/*
	 *	0 : Material Buffer 
	 *  1 : Bindless Textures Descriptor Array
	 */
	static inline std::unique_ptr<DescriptorSetLayout> m_DescriptorSetLayout;

	std::unique_ptr<DescriptorSet> m_DescriptorSet;
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_MODEL_HPP
