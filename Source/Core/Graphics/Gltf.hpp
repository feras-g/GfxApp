#pragma once

#include <vector>
#include <span>

#include <glm/glm.hpp>
#include <Core/Graphics/VertexDesc.hpp>
#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/AxisAlignedBoundingBox.h>
#include <Core/Graphics/Triangle.hpp>

/* Forward decls */
struct GLTFNode;
struct GLTFMesh;
struct cgltf_material;
struct cgltf_texture;

class RenderBackend;

enum GLTFLoadOption
{
	LOAD_OPTION_NONE,
	LOAD_OPTION_FLIP_Y_COORD	/* When loading the verticex, flip the Y for Vulkan. */
};

class GLTFScene
{
public:
	void createFromFile(RenderBackend& renderBackend, const char* filename, GLTFLoadOption loadOptions);
	std::vector<GLTFNode> nodes;

	void draw(RenderBackend& renderBackend, const GraphicsPipeline& pipeline, CommandBuffer cmdBuffer);
	bool loadFlipY() { return m_FlipY; };
	AxisAlignedBoundingBox aabb;

	DescriptorSetLayout& getDescriptorSetLayout() { return m_SceneDescriptorSetLayout; }
	DescriptorSet& getDescriptorSet() { return m_SceneDescriptorSet; }

protected:
	bool m_FlipY = false;

	std::string m_ModelWorkingDirAbsPath;

	/* Translates and creates cgltf_material/textures to the engine Material/Texture objects */
	void createMaterials(RenderBackend& renderBackend, cgltf_material* cgltfMaterials, size_t cgltfMaterialsCount);
	void createTextures(RenderBackend& renderBackend, cgltf_texture* gltfTextures, uint32_t textureCount);

	/* From the materials and textures arrays, create the descriptor set. Must be called after createMaterial/createTextures */
	DescriptorSetLayout m_SceneDescriptorSetLayout;
	DescriptorSet m_SceneDescriptorSet;
	void createDescriptorSet(RenderBackend& renderBackend);
	
	/* List of all resources in this model */
	std::vector<Texture> textures;
	DescriptorSet m_BindlesssTexturesDescriptorSet;

	/* Material used when the created mesh doesn't have materials */
	Material m_FallbackMaterial;
	Buffer m_MaterialsGPUBuffer;
	DescriptorSet m_MaterialsDescriptorSet;
	std::vector<Material> materials;

	BVH m_SceneBVH;
};

class NodeType
{
public:

	enum class Value : uint8_t
	{
		UNKNOWN = 0,
		SKIN = 1,
		MESH = 2,
		CAMERA = 3,
		LIGHT = 4,
		WEIGHTS = 5
	};

	NodeType(Value v) : m_Value(v){}

	bool operator==(const NodeType::Value& other) const { return other == m_Value; }

	const char* toString() const
	{
		if (m_Value == Value::SKIN) return "SKIN";
		if (m_Value == Value::MESH) return "MESH";
		if (m_Value == Value::CAMERA) return "CAMERA";
		if (m_Value == Value::LIGHT) return "LIGHT";
		if (m_Value == Value::WEIGHTS) return "WEIGHT";

		return "UNKNOWN";
	}

protected:
	Value m_Value = Value::UNKNOWN;
};

struct GLTFPrimitive
{
	const char* name = nullptr;
	uint32_t firstVertex = 0;
	uint32_t vertexCount = 0;
	uint32_t firstIndex = 0;
	uint32_t indexCount = 0;
	uint32_t materialId = 0;

	struct PushConstant
	{
		uint32_t materialId;
	};

	static inline PushConstantRange pushConstantRange
	{
		0, sizeof(PushConstant), ShaderStage::SHADER_STAGE_FRAGMENT
	};

	/* World space coordinates of the primitive's bounding box */
	AxisAlignedBoundingBox aabb;
};


struct MeshData
{
	std::vector<Vertex_PosNormalTexCoord::Element> vertices;
	std::vector<uint32_t> indices;
	std::vector<TriangleIndices> triangles;
};

struct GLTFMesh
{
	Mesh meshObject;
	MeshData meshData;
	AxisAlignedBoundingBox aabb;
	std::vector<GLTFPrimitive> primitives;
};

class GLTFNode
{
public:
	GLTFNode(NodeType type) : m_Type(type) {}
	const NodeType& type() const { return m_Type; }
	const char* name() const { return m_Name; }
	void setName(const char* name) { m_Name = name; }

	GLTFMesh mesh;

protected:
	NodeType m_Type;
	const char* m_Name;
	int parentNode = -1;
};