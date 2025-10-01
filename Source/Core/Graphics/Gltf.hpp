#pragma once

struct cgltf_material;
struct cgltf_texture;
struct cgltf_animation;
struct cgltf_node;

class RenderBackend;
class Model;
class SceneNode;
class Scene;

#include <numeric>
#include <memory>

class GLTFImporter
{
public:
	static bool LoadModelFromFile(RenderBackend& renderBackend, Scene& scene, Model& model, const char* filename);

protected:

	/* Translates and creates cgltf_material/textures to the engine Material/Texture objects */
	static void CreateMaterials(RenderBackend& renderBackend, Model& model, cgltf_material* cgltfMaterials, size_t cgltfMaterialsCount);
	static void CreateTextures(RenderBackend& renderBackend, Model& model, cgltf_texture* gltfTextures, uint32_t textureCount);
	static void CreateAnimations(Scene& scene, Model& model, cgltf_animation* animation, uint32_t animationsCount);
	static void CreateMeshes(RenderBackend& renderBackend, Model& model);
	static void TraverseGltfNodes(Scene& scene, Model& model, const cgltf_node& cgltfNode, int parentNodeIndex);
	static void InitializeSceneNodeFromGltfNode(Scene& scene, Model& model, const cgltf_node& cgltfNode);
	static void LinkSceneNodeToParent(Scene& scene, std::shared_ptr<SceneNode> pSceneNode, cgltf_node const* pParentCgltfNode);
	static void SetSceneNodeInfoFromCgltfNode(Scene& scene, std::shared_ptr<SceneNode> pSceneNode, cgltf_node const& cgltfNode);
};

