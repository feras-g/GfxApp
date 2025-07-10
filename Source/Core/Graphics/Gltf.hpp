#pragma once

#include <vector>
#include <span>

#include <glm/glm.hpp>
#include <Core/Graphics/VertexDesc.hpp>
#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/AABB.h>
#include <Core/Graphics/Triangle.hpp>
#include <Core/Graphics/ShaderDefinitions/Material.h>
#include <Core/SceneGraph/SceneNode.hpp>
#include <Core/Graphics/LightingManager.hpp>
#include <Core/Graphics/Model.hpp>

struct cgltf_material;
struct cgltf_texture;
struct cgltf_animation;
struct cgltf_node;

class RenderBackend;

class GLTFImporter
{
public:
	static bool LoadModelFromFile(RenderBackend& renderBackend, Model& model, const char* filename);

protected:

	/* Translates and creates cgltf_material/textures to the engine Material/Texture objects */
	static void CreateMaterials(RenderBackend& renderBackend, Model& model, cgltf_material* cgltfMaterials, size_t cgltfMaterialsCount);
	static void CreateTextures(RenderBackend& renderBackend, Model& model, cgltf_texture* gltfTextures, uint32_t textureCount);
	static void CreateAnimations(Model& scene, cgltf_animation* animation, uint32_t animationsCount);
	static void CreateMeshes(RenderBackend& renderBackend, Model& model);
	static void TraverseGltfNodes(Model& model, const cgltf_node& cgltfNode, int parentNodeIndex);
	static void CreateSceneNodeFromGltfNode(Model& model, const cgltf_node& cgltfNode, std::shared_ptr<SceneNode> pNode);
};

