#include "Gltf.hpp"

#define CGLTF_IMPLEMENTATION
#include <ThirdParty/cgltf/cgltf.h>

#include <string>

#include <Core/Util/Assert.hpp>
#include <Core/Util/Logger.h>
#include <Core/Util/Utils.h>

#include <Core/Util/Timer.h>

const std::string modelBaseFolder = GenericUtils::getWorkingDirectoryPath() + "/Assets/Models/";

static NodeType findNodeType(const cgltf_node& node)
{
	if (node.skin) return NodeType(NodeType::Value::SKIN);
	if (node.mesh) return NodeType(NodeType::Value::MESH);
	if (node.camera) return NodeType(NodeType::Value::CAMERA);
	if (node.light) return NodeType(NodeType::Value::LIGHT);
	if (node.weights) return NodeType(NodeType::Value::WEIGHTS);

	return NodeType(NodeType::Value::UNKNOWN);
}

static void processMeshNode(GltfModel& gltfModel, Node& node, glm::mat4& modelMatrix, const cgltf_mesh& meshNode)
{
	node.setName(meshNode.name);
	LOG_INFO("{} Node : {}", node.type().toString(), node.name());

	for (size_t prim = 0; prim < meshNode.primitives_count; prim++)
	{
		PrimitiveNode primitive;
		const cgltf_primitive& cgltfPrimitive = meshNode.primitives[prim];

		const size_t vertexOffset = gltfModel.meshData.vertices.size();

		/* Primitive information */
		primitive.firstVertex = vertexOffset;
		primitive.vertexCount = cgltfPrimitive.attributes[0].data->count;

		if (cgltfPrimitive.indices)
		{
			//size_t numIndices = cgltf_accessor_unpack_indices(cgltfPrimitive.indices, nullptr, sizeof(decltype(gltfModel.meshData.indices)::value_type), cgltfPrimitive.indices->count);

			primitive.firstIndex = gltfModel.meshData.indices.size();
			primitive.indexCount = cgltfPrimitive.indices->count;

			LOG_INFO("Primitive {} : firstIndex {} ; indexCount {}", prim, primitive.firstIndex, primitive.indexCount);

			/* Index data */
			for (size_t idx = 0; idx < cgltfPrimitive.indices->count; idx++)
			{
				gltfModel.meshData.indices.push_back(vertexOffset + cgltf_accessor_read_index(cgltfPrimitive.indices, idx));
			}
		}
		node.mesh.primitives.push_back(primitive);

		/* Vertex data */
		const int flipY = gltfModel.loadFlipY();
		gltfModel.meshData.vertices.resize(gltfModel.meshData.vertices.size() + primitive.vertexCount);
		for (size_t attr = 0; attr < cgltfPrimitive.attributes_count; attr++)
		{
			const cgltf_attribute& attribute = cgltfPrimitive.attributes[attr];
			const size_t numComponents = cgltf_num_components(attribute.data->type);

			if (attribute.type == cgltf_attribute_type_position)
			{
				const cgltf_size numComponents = cgltf_num_components(attribute.data->type);
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &gltfModel.meshData.vertices[vertexOffset + i].position.x, numComponents);
					gltfModel.meshData.vertices[vertexOffset + i].position = modelMatrix * gltfModel.meshData.vertices[vertexOffset + i].position;
					flipY ? gltfModel.meshData.vertices[vertexOffset + i].position.y *= -1.0f : gltfModel.meshData.vertices[vertexOffset + i].position.y;
				}
			}
			else if (attribute.type == cgltf_attribute_type_normal)
			{
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &gltfModel.meshData.vertices[vertexOffset + i].normal.x, numComponents);
					flipY ? gltfModel.meshData.vertices[vertexOffset + i].normal.y *= -1.0f : gltfModel.meshData.vertices[vertexOffset + i].normal.y;
				}
			}
			else if (attribute.type == cgltf_attribute_type_texcoord)
			{
				const cgltf_size numComponents = cgltf_num_components(attribute.data->type);
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &gltfModel.meshData.vertices[vertexOffset + i].texcoord.x, numComponents);
				}
			}
		}

	}
}

/* Dispatches to the node-specialized processing function */
static void process(GltfModel& model, Node& node, const cgltf_node& cgltfNode)
{
	glm::mat4 modelMatrix;
	cgltf_node_transform_world(&cgltfNode, glm::value_ptr(modelMatrix));

	if (node.type() == NodeType::Value::SKIN)
	{

	}

	if (node.type() == NodeType::Value::MESH)
	{
		processMeshNode(model, node, modelMatrix, *cgltfNode.mesh);
	}

	if (node.type() == NodeType::Value::CAMERA)
	{

	}

	if (node.type() == NodeType::Value::LIGHT)
	{

	}

	if (node.type() == NodeType::Value::WEIGHTS)
	{

	}
}

static void traverse(GltfModel& model, const cgltf_node& cgltfNode)
{
	Node node = Node(findNodeType(cgltfNode));

	process(model, node, cgltfNode);

	model.nodes.push_back(node);
	
	for (size_t i = 0; i < cgltfNode.children_count; i++)
	{
		traverse(model, *cgltfNode.children[i]);
	}
}

void GltfModel::createFromFile(RenderBackend& renderBackend, const char* filename, GltfLoadOption loadOptions)
{
	if ((loadOptions & GltfLoadOption::LOAD_OPTION_FLIP_Y_COORD) == GltfLoadOption::LOAD_OPTION_FLIP_Y_COORD)
	{
		m_FlipY = true;
	}

	cgltf_options options = { 0 };
	cgltf_data* data = nullptr;
	cgltf_result result = cgltf_parse_file(&options, (modelBaseFolder + filename).c_str(), &data);
	if (result == cgltf_result_success)
	{
		result = cgltf_load_buffers(&options, data, (modelBaseFolder + filename).c_str());

		if (result == cgltf_result_success)
		{
			for (size_t i = 0; i < data->nodes_count; i++)
			{
				traverse(*this, data->nodes[i]);
			}
		}

		cgltf_free(data);
	}

	mesh = getOrCreateMesh(renderBackend);
}

void GltfModel::draw(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
	for (Node& node : nodes)
	{
		if (node.type() == NodeType::Value::MESH)
		{
			renderBackend.bindVertexBuffer(cmdBuffer, mesh.getVertexBuffer());
			renderBackend.bindIndexBuffer(cmdBuffer, mesh.getIndexBuffer());
			for (PrimitiveNode& primitive : node.mesh.primitives)
			{
				renderBackend.drawIndexed(primitive.indexCount, mesh.getInstanceCount(), primitive.firstIndex, 0);
			}
		}
	}
}

Mesh& GltfModel::getOrCreateMesh(RenderBackend& renderBackend)
{
	if (isMeshCreated == false)
	{
		mesh.createFromData<Vertex::PosNormalTexCoord>(renderBackend, meshData.vertices, meshData.indices);
	}

	return mesh;
}
