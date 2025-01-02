#pragma once

#include <vector>
#include <span>

#include <glm/glm.hpp>
#include <Core/Graphics/VertexDesc.hpp>
#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/AxisAlignedBoundingBox.h>
#include <Core/Graphics/Triangle.hpp>

/* Forward decls */
struct MeshNode;
struct cgltf_material;
struct cgltf_texture;

class RenderBackend;

enum SceneLoadOption
{
	LOAD_OPTION_NONE,
	LOAD_OPTION_FLIP_Y_COORD	/* When loading the verticex, flip the Y for Vulkan. */
};

class Scene
{
public:
	void createFromFile(RenderBackend& renderBackend, const char* filename, SceneLoadOption loadOptions);

	void draw(RenderBackend& renderBackend, const DescriptorSet& frameDescriptorSet, const GraphicsPipeline& pipeline, CommandBuffer cmdBuffer);
	bool loadFlipY() { return m_FlipY; };
	
	int sceneGlobalAabbIndex = -1;

	void printSceneStats();

	std::vector<MeshNode> meshNodes;
	std::vector<AABB> aabbs;
	std::vector<Material> materials;
	std::vector<Texture> textures;


	DescriptorSetLayout& getDescriptorSetLayout() { return m_SceneDescriptorSetLayout; }
	DescriptorSet& getDescriptorSet() { return m_SceneDescriptorSet; }

protected:
	bool m_FlipY = false;

	std::string m_ModelWorkingDirAbsPath;

	/* Translates and creates cgltf_material/textures to the engine Material/Texture objects */
	void createMaterials(RenderBackend& renderBackend, cgltf_material* cgltfMaterials, size_t cgltfMaterialsCount);
	void createTextures(RenderBackend& renderBackend, cgltf_texture* gltfTextures, uint32_t textureCount);

	/* 
		Create a single "uber" vertex/index buffer holding the whole scene's vertex/index data, 
		so that it is only bound once at draw time.
		Sub-meshes are contiguous sections of this global buffer.
	*/
	Mesh m_SceneGlobalMesh;
	void createSceneGlobalMesh(RenderBackend& renderBackend);

	/* From the materials and textures arrays, create the descriptor set. Must be called after createMaterial/createTextures */
	DescriptorSetLayout m_SceneDescriptorSetLayout;
	DescriptorSet m_SceneDescriptorSet;
	void createDescriptorSet(RenderBackend& renderBackend);
	
	/* List of all resources in this model */
	DescriptorSet m_BindlesssTexturesDescriptorSet;

	/* Material used when the created mesh doesn't have materials */
	Material m_DefaultMaterial;
	Buffer m_MaterialsGPUBuffer;
	DescriptorSet m_MaterialsDescriptorSet;

	BVH m_SceneBVH;
};

/* A primitive is a part of a mesh, describing a section of the vertex/index buffer */
struct PrimitiveNode
{
	uint32_t firstVertex = 0;
	uint32_t vertexCount = 0;
	uint32_t firstIndex = 0;
	uint32_t indexCount = 0;
	uint32_t materialId = 0;

	glm::mat4 worldMatrix;

	glm::vec4 debugColor{ 1.0f, 1.0f, 1.0f, 1.0f };

	struct PushConstant
	{
		glm::mat4 worldMatrix;
		glm::vec4 debugColor;
		uint32_t materialId;
	};

	static inline PushConstantRange pushConstantRange
	{
		0, sizeof(PushConstant), (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT)
	};

	int aabbIndex = -1;
};

struct MeshNode
{
	int meshIndex = -1;
	int nodeIndex = -1;
	std::string name = "?";
	std::vector<PrimitiveNode> primitiveNodes;
	glm::mat4 worldMatrix;
};
