#pragma once

#include <vector>
#include <glm/glm.hpp>
#include <Core/Graphics/VertexDesc.hpp>
#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/AxisAlignedBoundingBox.h>

struct Node;
class RenderBackend;

struct Triangle
{
	uint32_t idx0;
	uint32_t idx1;
	uint32_t idx2;
};

struct GlobalMeshData
{
	std::vector<Vertex_PosNormalTexCoord::Element> vertices;
	std::vector<uint32_t> indices;
	std::vector<Triangle> triangles;
};

enum GltfLoadOption
{
	LOAD_OPTION_NONE,
	LOAD_OPTION_FLIP_Y_COORD	/* When loading the verticex, flip the Y for Vulkan. */
};

class GltfModel
{
public:
	void createFromFile(RenderBackend& renderBackend, const char* filename, GltfLoadOption loadOptions);
	std::vector<Node> nodes;
	GlobalMeshData meshData;

	void draw(RenderBackend& renderBackend, CommandBuffer cmdBuffer);

	bool isMeshCreated = false;

	Mesh& getOrCreateMesh(RenderBackend& renderBackend);
	Mesh mesh;

	bool loadFlipY() { return m_FlipY; };

	AxisAlignedBoundingBox aabb;

protected:
	bool m_FlipY = false;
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

struct PrimitiveNode
{
	const char* name = nullptr;
	uint32_t firstVertex = 0;
	uint32_t vertexCount = 0;
	uint32_t firstIndex = 0;
	uint32_t indexCount = 0;

	/* World space coordinates of the primitive's bounding box */
	AxisAlignedBoundingBox aabb;
	Material* material = nullptr;
};

struct MeshNode
{
	std::vector<PrimitiveNode> primitives;
	AxisAlignedBoundingBox aabb;
};

class Node
{
public:
	Node(NodeType type) : m_Type(type) {}
	const NodeType& type() const { return m_Type; }
	const char* name() const { return m_Name; }
	void setName(const char* name) { m_Name = name; }

	MeshNode mesh;

protected:
	NodeType m_Type;
	const char* m_Name;
	int parentNode = -1;
};