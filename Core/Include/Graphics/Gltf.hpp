#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_GLTF_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_GLTF_HPP


struct cgltf_material;
struct cgltf_texture;
struct cgltf_animation;
struct cgltf_node;

class RenderBackend;
class Model;
class SceneNode;
class Scene;

#include <string>
#include <memory>

class GLTFImporter
{
public:
	/*
	 *  renderBackend :
	 *  scene :
	 *  model :
	 *	filename : A path to the model to load (ex: Assets/Model/example.glb)
	 */
	static bool LoadModelFromFile(RenderBackend& renderBackend, Scene& scene, Model& model, const std::string& filename);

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


#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_GLTF_HPP