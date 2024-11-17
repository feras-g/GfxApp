#include "Gltf.hpp"

#define CGLTF_IMPLEMENTATION
#include <ThirdParty/cgltf/cgltf.h>

#include <string>
#include <unordered_set>

#include <Core/Util/Assert.hpp>
#include <Core/Util/Logger.h>
#include <Core/Util/Utils.h>

#include <Core/Util/Timer.h>

#include <Core/Image.h>

#include <future>

#include <Core/Graphics/Components/RenderBackend.h>
#include <Core/Graphics/Renderers/DebugMeshes.hpp>

const std::string modelBaseFolder = GenericUtils::getWorkingDirectoryPath() + "/Assets/Models/";

static std::unordered_set<cgltf_material*> gltfMaterials;

/* Additional information about a gltf textures gathered from processing the different gltf node : which format, sampler to use etc ... */
struct GltfTextureInfo
{
	size_t id = 0;
	enum class TextureType
	{
		INVALID,
		BASE_COLOR,
		NORMAL,
		EMISSIVE,
		METALLIC_ROUGHNESS,
	} textureType = TextureType::INVALID;

	constexpr Format GetFormat()
	{
		ENGINE_ASSERT(textureType != TextureType::INVALID);
		switch (textureType)
		{
		case TextureType::INVALID:
			return Format::NONE;
		case TextureType::BASE_COLOR:
			return Format::R8G8B8A8_UNORM;
		case TextureType::NORMAL:
			return Format::R8G8B8A8_UNORM;
		case TextureType::EMISSIVE:
			return Format::R8G8B8A8_UNORM;
		case TextureType::METALLIC_ROUGHNESS:
			return Format::R8G8B8A8_UNORM;
		default:
			break;
		}
	}
};

/* Maps a texture pointer to an index in the array of API texture objects created */
static std::unordered_map<cgltf_texture*, GltfTextureInfo> gltfTextureInfos;
static std::unordered_map<cgltf_material*, Material> gltfMaterialInfos;


/* The image files */
static std::vector<Image> images;

/* The API texture objects */
static std::vector<Texture> apiTextures;
static std::vector<Material> materials;

static NodeType findNodeType(const cgltf_node& node)
{
	if (node.skin) return NodeType(NodeType::Value::SKIN);
	if (node.mesh) return NodeType(NodeType::Value::MESH);
	if (node.camera) return NodeType(NodeType::Value::CAMERA);
	if (node.light) return NodeType(NodeType::Value::LIGHT);
	if (node.weights) return NodeType(NodeType::Value::WEIGHTS);

	return NodeType(NodeType::Value::UNKNOWN);
}

static void processMeshNode(GLTFModel& gltfModel, Node& node, glm::mat4& modelMatrix, const cgltf_mesh& meshNode)
{
	node.setName(meshNode.name);
	LOG_INFO("{} Node : {}", node.type().toString(), node.name());

	/* GLTF Primitive */
	node.mesh.primitives.resize(meshNode.primitives_count);
	for (size_t primitiveIdx = 0; primitiveIdx < meshNode.primitives_count; primitiveIdx++)
	{
		const cgltf_primitive& cgltfPrimitive = meshNode.primitives[primitiveIdx];
		const size_t vertexOffset = node.mesh.meshData.vertices.size();
		const size_t triangleOffset = node.mesh.meshData.triangles.size();

		/* Primitive information */
		PrimitiveNode primitive;

		if (cgltfPrimitive.indices)
		{
			primitive.firstIndex = node.mesh.meshData.indices.size();
			primitive.indexCount = cgltfPrimitive.indices->count;

			LOG_INFO("Primitive {} : firstIndex {} ; indexCount {}", primitiveIdx, primitive.firstIndex, primitive.indexCount);

			node.mesh.meshData.indices.resize(node.mesh.meshData.indices.size() + primitive.indexCount);
			node.mesh.meshData.triangles.resize(triangleOffset + primitive.indexCount / 3);

			/* Index data */
			for (size_t idx = 0; idx + 2 < primitive.indexCount; idx += 3)
			{
				const uint32_t idx0 = vertexOffset + cgltf_accessor_read_index(cgltfPrimitive.indices, idx + 0);
				const uint32_t idx1 = vertexOffset + cgltf_accessor_read_index(cgltfPrimitive.indices, idx + 1);
				const uint32_t idx2 = vertexOffset + cgltf_accessor_read_index(cgltfPrimitive.indices, idx + 2);

				node.mesh.meshData.indices[primitive.firstIndex + idx + 0] = idx0;
				node.mesh.meshData.indices[primitive.firstIndex + idx + 1] = idx1;
				node.mesh.meshData.indices[primitive.firstIndex + idx + 2] = idx2;

				/* Store the indices forming a triangle */
				TriangleIndices& tri = node.mesh.meshData.triangles[triangleOffset + idx / 3];
				tri.idx0 = idx0;
				tri.idx1 = idx1;
				tri.idx2 = idx2;
			}
		}

		/* Vertex data */
		const int flipY = gltfModel.loadFlipY();
		primitive.firstVertex = vertexOffset;
		primitive.vertexCount = cgltfPrimitive.attributes[0].data->count;
		node.mesh.meshData.vertices.resize(node.mesh.meshData.vertices.size() + primitive.vertexCount);
		for (size_t attr = 0; attr < cgltfPrimitive.attributes_count; attr++)
		{
			const cgltf_attribute& attribute = cgltfPrimitive.attributes[attr];
			const size_t numComponents = cgltf_num_components(attribute.data->type);

			if (attribute.type == cgltf_attribute_type_position)
			{
				const cgltf_size numComponents = cgltf_num_components(attribute.data->type);
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &node.mesh.meshData.vertices[vertexOffset + i].position.x, numComponents);
					node.mesh.meshData.vertices[vertexOffset + i].position = modelMatrix * node.mesh.meshData.vertices[vertexOffset + i].position;
					if (flipY)
					{
						node.mesh.meshData.vertices[vertexOffset + i].position.y *= -1.0f;
					}
				}

				/* Set bounding box of this primitive */
				primitive.aabb.pMin = glm::vec3(attribute.data->min[0], attribute.data->min[1], attribute.data->min[2]);
				primitive.aabb.pMax = glm::vec3(attribute.data->max[0], attribute.data->max[1], attribute.data->max[2]);
				primitive.aabb.pMin = modelMatrix * glm::vec4(primitive.aabb.pMin, 1.0f);
				primitive.aabb.pMax = modelMatrix * glm::vec4(primitive.aabb.pMax, 1.0f);
			}
			else if (attribute.type == cgltf_attribute_type_normal)
			{
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &node.mesh.meshData.vertices[vertexOffset + i].normal.x, numComponents);
					//if (flipY)
					//{
					//	node.mesh.meshData.vertices[vertexOffset + i].normal.y *= -1.0f;
					//}
				}
			}
			else if (attribute.type == cgltf_attribute_type_texcoord)
			{
				const cgltf_size numComponents = cgltf_num_components(attribute.data->type);
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &node.mesh.meshData.vertices[vertexOffset + i].texcoord.x, numComponents);
				}
			}
		}

		/*
			Bounding box updates for mesh (bounding box of encompassing all primitives) 
			and current primitive
		*/
		/* Update the global bounding box (bounding box of the whole mesh) */
		node.mesh.aabb.pMin.x = std::min(node.mesh.aabb.pMin.x, primitive.aabb.pMin.x);
		node.mesh.aabb.pMin.y = std::min(node.mesh.aabb.pMin.y, primitive.aabb.pMin.y);
		node.mesh.aabb.pMin.z = std::min(node.mesh.aabb.pMin.z, primitive.aabb.pMin.z);

		node.mesh.aabb.pMax.x = std::max(node.mesh.aabb.pMax.x, primitive.aabb.pMax.x);
		node.mesh.aabb.pMax.y = std::max(node.mesh.aabb.pMax.y, primitive.aabb.pMax.y);
		node.mesh.aabb.pMax.z = std::max(node.mesh.aabb.pMax.z, primitive.aabb.pMax.z);

		if (flipY)
		{
			primitive.aabb.pMin.y *= -1;
			primitive.aabb.pMax.y *= -1;

			node.mesh.aabb.pMin.y *= -1;
			node.mesh.aabb.pMax.y *= -1;
		}

		const glm::vec3 primitiveAABBCenter = (primitive.aabb.pMin + primitive.aabb.pMax) * 0.5f;
		const glm::vec3 primitiveAABBExtent = primitive.aabb.pMax - primitive.aabb.pMin;

		/* Debug mesh for this primitive's bounding box */
		glm::mat4 m = glm::translate(glm::identity<glm::mat4>(), primitiveAABBCenter);
		m =	glm::scale(m, primitiveAABBExtent);
		DebugMeshes::addDebugCube(m);

		/* Material should already be loaded before calling processMeshNode() */
		if (cgltfPrimitive.material)
		{
			primitive.material = &gltfMaterialInfos.at(cgltfPrimitive.material);
		}
		else
		{
			LOG_INFO("No material");
		}

		node.mesh.primitives[primitiveIdx] = primitive;
	}
}

/* Dispatches to the node-specialized processing function */
static void process(GLTFModel& model, Node& node, const cgltf_node& cgltfNode)
{
	glm::mat4 modelMatrix;
	cgltf_node_transform_world(&cgltfNode, glm::value_ptr(modelMatrix));

	if (node.type() == NodeType::Value::SKIN)
	{

	}

	if (node.type() == NodeType::Value::MESH)
	{
		double start = Timer::getTime();
		processMeshNode(model, node, modelMatrix, *cgltfNode.mesh);
		double end = Timer::getTime();
		LOG_INFO("processMeshNode took {} seconds", end - start);

		/* Add bounding box for the whole mesh */
		glm::mat4 m = glm::translate(glm::identity<glm::mat4>(), (node.mesh.aabb.pMin + node.mesh.aabb.pMax) * 0.5f);
		m = glm::scale(m, node.mesh.aabb.pMax - node.mesh.aabb.pMin);
		DebugMeshes::addDebugCube(m);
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

static void traverse(GLTFModel& model, const cgltf_node& cgltfNode)
{
	Node node = Node(findNodeType(cgltfNode));

	process(model, node, cgltfNode);

	model.nodes.push_back(node);
	
	for (size_t i = 0; i < cgltfNode.children_count; i++)
	{
		traverse(model, *cgltfNode.children[i]);
	}
}

static void loadImagesAsync(RenderBackend& renderBackend, std::string textureDirectory, cgltf_texture* textures, size_t texturesCount)
{
	LOG_DEBUG("{} textures", texturesCount);
	double start = Timer::getTime();

	std::vector<std::future<void>> futuresLoadImages;
	std::vector<std::future<void>> futuresCreateApiTextures;

	images.resize(texturesCount);
	for (uint32_t i = 0; i < texturesCount; i++)
	{
		gltfTextureInfos[&textures[i]].id = i;
		std::future<void> f = std::async(std::launch::async, &Image::loadFromFile, std::ref(images[i]), textureDirectory + textures[i].image->uri);
		futuresLoadImages.push_back(std::move(f));
	}
	for (size_t i = 0; i < futuresLoadImages.size(); i++)
	{
		futuresLoadImages[i].get();
		LOG_DEBUG("Texture {} Dims = ({}x{}x{})", i, images[i].imageInfo.width, images[i].imageInfo.height, images[i].imageInfo.channels);
	}
	double end = Timer::getTime();
	
	//for (size_t i = 0; i < futuresLoadImages.size(); i++)
	//{
	//	futuresLoadImages[i].get();
	//	LOG_DEBUG("Texture {} Dims = ({}x{}x{})", i, images[i].imageInfo.width, images[i].imageInfo.height, images[i].imageInfo.channels);
	//}
	
	LOG_INFO("Load images took {} s", end - start);
}

static void loadMaterials(cgltf_material* gltfMaterials, size_t gltfMaterialCount)
{
	// gltf material to Material
	for (size_t i = 0; i < gltfMaterialCount; i++)
	{
		Material material;
		cgltf_material* gltfMaterial = &gltfMaterials[i];

		if(gltfMaterial->has_pbr_metallic_roughness)
		{
			/* Material may not have textures; only colors for example */
			if (gltfMaterial->pbr_metallic_roughness.base_color_texture.texture)
			{
				material.textureIds.baseColorTexId = gltfTextureInfos.at(gltfMaterial->pbr_metallic_roughness.base_color_texture.texture).id;
				gltfTextureInfos.at(gltfMaterial->pbr_metallic_roughness.base_color_texture.texture).textureType = GltfTextureInfo::TextureType::BASE_COLOR;
			}

			if (gltfMaterial->pbr_metallic_roughness.metallic_roughness_texture.texture)
			{
				material.textureIds.metallicRoughnessTexId = gltfTextureInfos.at(gltfMaterial->pbr_metallic_roughness.metallic_roughness_texture.texture).id;
				gltfTextureInfos.at(gltfMaterial->pbr_metallic_roughness.metallic_roughness_texture.texture).textureType = GltfTextureInfo::TextureType::METALLIC_ROUGHNESS;
			}

			gltfMaterial->pbr_metallic_roughness.base_color_factor;
			gltfMaterial->pbr_metallic_roughness.metallic_factor;
			gltfMaterial->pbr_metallic_roughness.roughness_factor;
		}
		else if (gltfMaterial->has_pbr_specular_glossiness)
		{
			LOG_DEBUG("");
		}

		if (gltfMaterial->emissive_texture.texture)
		{
			material.textureIds.emissiveTexId = gltfTextureInfos.at(gltfMaterial->emissive_texture.texture).id;
			gltfTextureInfos.at(gltfMaterial->emissive_texture.texture).textureType = GltfTextureInfo::TextureType::EMISSIVE;
		}

		if (gltfMaterial->normal_texture.texture)
		{
			material.textureIds.normalTexId = gltfTextureInfos.at(gltfMaterial->normal_texture.texture).id;
			gltfTextureInfos.at(gltfMaterial->normal_texture.texture).textureType = GltfTextureInfo::TextureType::NORMAL;
		}

		material.emissiveColor[0] = gltfMaterial->emissive_factor[0];
		material.emissiveColor[1] = gltfMaterial->emissive_factor[1];
		material.emissiveColor[2] = gltfMaterial->emissive_factor[2];
		material.emissiveStrength = static_cast<float>(gltfMaterial->emissive_strength.emissive_strength);

		/* Other material properties */
		material.unlit = gltfMaterial->unlit;
		material.doubleSided = gltfMaterial->double_sided;

		gltfMaterialInfos[gltfMaterial] = material;
	}
}

static void createTextures(RenderBackend& renderBackend, cgltf_texture* gltfTextures, uint32_t textureCount)
{
	// Create the API texture objects
	// Must be called after all GLTF materials have been processed
	apiTextures.resize(textureCount);
	for (size_t i = 0; i < apiTextures.size(); i++)
	{
		apiTextures[i].desc =
		{
			.width = (uint32_t)images[i].imageInfo.width,
			.height = (uint32_t)images[i].imageInfo.height,
			.format = gltfTextureInfos.at(&gltfTextures[i]).GetFormat(),
			.imageLayout = ImageLayout::UNDEFINED,
			.imageAspect = ImageAspect::ASPECT_COLOR,
			.imageType = ImageType::TEXTURE_2D,
			.imageUsage = ImageUsage::USAGE_SAMPLED
		};

		renderBackend.createTexture(apiTextures[i], images[i].getDataPtr(), images[i].getSizeBytes());
	}
}


void GLTFModel::createFromFile(RenderBackend& renderBackend, const char* filename, GltfLoadOption loadOptions)
{
	if ((loadOptions & GltfLoadOption::LOAD_OPTION_FLIP_Y_COORD) == GltfLoadOption::LOAD_OPTION_FLIP_Y_COORD)
	{
		m_FlipY = true;
	}

	/* Absolute path containing the model name */
	std::string fullAbsolutePath = modelBaseFolder + filename;
	/* Absolute Path of the working directory of the model file */
	std::string workingDirAbsolutePath = fullAbsolutePath.substr(0, fullAbsolutePath.find_last_of("/")+1);

	cgltf_options options = { 0 };
	cgltf_data* data = nullptr;
	cgltf_result result = cgltf_parse_file(&options, fullAbsolutePath.c_str(), &data);
	if (result == cgltf_result_success)
	{
		result = cgltf_load_buffers(&options, data, (modelBaseFolder + filename).c_str());

		/* 1. Load resources (Images, Materials etc)*/
		LOG_DEBUG("=== GLTF MODEL DEBUG INFO ===");

		/* Load images async */
		loadImagesAsync(renderBackend, workingDirAbsolutePath, data->textures, data->textures_count);
		loadMaterials(data->materials, data->materials_count);

		/* 3. Create API objects (Textures, Descriptor sets ...) */
		createTextures(renderBackend, data->textures, data->textures_count);

		LOG_DEBUG("{} materials", gltfMaterials.size());
		for (auto elt : gltfMaterials)
		{
			LOG_DEBUG("Material {}", (uint64_t)elt);
		}

		LOG_DEBUG("==============================", data->images_count);

		/* 2. Load nodes */
		if (result == cgltf_result_success)
		{
			for (size_t i = 0; i < data->nodes_count; i++)
			{
				traverse(*this, data->nodes[i]);
			}
		}

		cgltf_free(data);
	}

	for (Node& node : nodes)
	{
		if (node.type() == NodeType::Value::MESH)
		{
			getOrCreateMesh(node.mesh, renderBackend);
		}
	}
}

void GLTFModel::draw(RenderBackend& renderBackend, const GraphicsPipeline& pipeline,CommandBuffer cmdBuffer)
{
	for (Node& node : nodes)
	{
		if (node.type() == NodeType::Value::MESH)
		{
			renderBackend.bindDescriptorSet(cmdBuffer, 1, pipeline, node.mesh.meshObject.getDescriptorSet());
			renderBackend.bindVertexBuffer(cmdBuffer, node.mesh.meshObject.getVertexBuffer());
			renderBackend.bindIndexBuffer(cmdBuffer, node.mesh.meshObject.getIndexBuffer());
			for (PrimitiveNode& primitive : node.mesh.primitives)
			{
				renderBackend.drawIndexed(primitive.indexCount, node.mesh.meshObject.getInstanceCount(), primitive.firstIndex, 0);
			}
		}
	}
}

void GLTFModel::getOrCreateMesh(MeshNode& meshNode, RenderBackend& renderBackend)
{
	if (isMeshCreated == false)
	{
		meshNode.meshObject.createFromData<Vertex_PosNormalTexCoord::Element>(renderBackend, meshNode.meshData.vertices, meshNode.meshData.indices, meshNode.meshData.triangles);
	}
}
