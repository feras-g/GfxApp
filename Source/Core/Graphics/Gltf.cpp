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
#include <Core/Graphics/Mesh.h>

/* Temporary mesh data filled during node traversal, read at mesh creation time, deleted after */
struct GeometryData
{
	std::vector<Vertex_PosNormalTexCoord::Element> vertices;
	std::vector<uint32_t> indices;
	std::vector<TriangleIndices> triangles;

	void clear()
	{
		vertices.clear();
		indices.clear();
		triangles.clear();
	}
};

static std::vector<GeometryData> s_GeometryData;

/* Additional information about a cgltf_texture gathered from processing the different gltf nodes : which format, sampler to use etc ... */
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
static std::unordered_map<cgltf_texture*, GltfTextureInfo> s_cgltfTextureToTextureInfo;
static std::unordered_map<cgltf_material*, Material> s_cgltfMaterialToMaterial; // Maps a cgltf_material pointer to the create Material object (useful to avoid create multiple time the same material)
static std::unordered_map<cgltf_material*, size_t> s_cgltfMaterialToMaterialId;


static void processMeshNode(Scene& scene, MeshNode& meshNode, const cgltf_mesh& gltfMeshNode)
{
	const bool flipY = scene.loadFlipY();

	/* GLTF Primitive */
	GeometryData& geometry = s_GeometryData[meshNode.nodeIndex];
	scene.meshNodes[meshNode.nodeIndex].primitiveNodes.resize(gltfMeshNode.primitives_count);
	for (size_t primitiveIdx = 0; primitiveIdx < gltfMeshNode.primitives_count; primitiveIdx++)
	{
		const cgltf_primitive& cgltfPrimitive = gltfMeshNode.primitives[primitiveIdx];
		const size_t vertexOffset = geometry.vertices.size();
		const size_t triangleOffset = geometry.triangles.size();

		/* Primitive information */
		PrimitiveNode primitiveNode;
		primitiveNode.worldMatrix = glm::identity<glm::mat4>();

		if (cgltfPrimitive.indices)
		{
			primitiveNode.firstIndex = geometry.indices.size();
			primitiveNode.indexCount = cgltfPrimitive.indices->count;

			geometry.indices.resize(geometry.indices.size() + primitiveNode.indexCount);
			geometry.triangles.resize(triangleOffset + primitiveNode.indexCount / 3);

			/* Index data */
			for (size_t idx = 0; idx + 2 < primitiveNode.indexCount; idx += 3)
			{
				const uint32_t idx0 = vertexOffset + cgltf_accessor_read_index(cgltfPrimitive.indices, idx + 0);
				const uint32_t idx1 = vertexOffset + cgltf_accessor_read_index(cgltfPrimitive.indices, idx + 1);
				const uint32_t idx2 = vertexOffset + cgltf_accessor_read_index(cgltfPrimitive.indices, idx + 2);

				geometry.indices[primitiveNode.firstIndex + idx + 0] = idx0;
				geometry.indices[primitiveNode.firstIndex + idx + 1] = idx1;
				geometry.indices[primitiveNode.firstIndex + idx + 2] = idx2;

				/* Store the indices forming a triangle */
				TriangleIndices& tri = geometry.triangles[triangleOffset + idx / 3];
				tri.idx0 = idx0;
				tri.idx1 = idx1;
				tri.idx2 = idx2;
			}
		}

		/* Vertex data */
		primitiveNode.firstVertex = vertexOffset;
		primitiveNode.vertexCount = cgltfPrimitive.attributes[0].data->count;
		geometry.vertices.resize(geometry.vertices.size() + primitiveNode.vertexCount);

		for (size_t attr = 0; attr < cgltfPrimitive.attributes_count; attr++)
		{
			const cgltf_attribute& attribute = cgltfPrimitive.attributes[attr];
			const size_t numComponents = cgltf_num_components(attribute.data->type);

			if (attribute.type == cgltf_attribute_type_position)
			{
				const cgltf_size numComponents = cgltf_num_components(attribute.data->type);
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &geometry.vertices[vertexOffset + i].position.x, numComponents);
					geometry.vertices[vertexOffset + i].position = geometry.vertices[vertexOffset + i].position;
					if (flipY)
					{
						geometry.vertices[vertexOffset + i].position.y *= -1.0f;
					}
				}

				/* Set bounding box of this primitive */
				primitiveNode.aabbIndex = scene.aabbs.size();
				AABB& primitiveAabb = scene.aabbs.emplace_back(AABB());

				primitiveAabb.pMin = meshNode.worldMatrix * glm::vec4(attribute.data->min[0], attribute.data->min[1], attribute.data->min[2], 1.0f);
				primitiveAabb.pMax = meshNode.worldMatrix * glm::vec4(attribute.data->max[0], attribute.data->max[1], attribute.data->max[2], 1.0f);

				if (flipY)
				{
					primitiveAabb.pMin.y *= -1;
					primitiveAabb.pMax.y *= -1;
				}
			}
			else if (attribute.type == cgltf_attribute_type_normal)
			{
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &geometry.vertices[vertexOffset + i].normal.x, numComponents);
					if (flipY)
					{
						geometry.vertices[vertexOffset + i].normal.y *= -1.0f;
					}
				}
			}
			else if (attribute.type == cgltf_attribute_type_texcoord)
			{
				const cgltf_size numComponents = cgltf_num_components(attribute.data->type);
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &geometry.vertices[vertexOffset + i].texcoord.x, numComponents);
				}
			}
		}

		/*
			Bounding box updates for mesh (bounding box of encompassing all primitives)
			and current primitive
		*/
		/* Update the global bounding box (bounding box of the whole mesh) */
		AABB& primitiveAabb = scene.aabbs[primitiveNode.aabbIndex];
		const glm::vec3 primitiveAABBCenter = (primitiveAabb.pMin + primitiveAabb.pMax) * 0.5f;
		const glm::vec3 primitiveAABBExtent = primitiveAabb.pMax - primitiveAabb.pMin;

		/* Debug mesh for this primitive's bounding box */
		glm::mat4 T = glm::translate(glm::identity<glm::mat4>(), primitiveAABBCenter);
		glm::mat4 S = glm::scale(glm::identity<glm::mat4>(), primitiveAABBExtent);

		/* Material should already be loaded before calling processMeshNode() */
		if (cgltfPrimitive.material)
		{
			primitiveNode.materialId = s_cgltfMaterialToMaterialId.at(cgltfPrimitive.material);
		}
		else
		{
			LOG_INFO("No material");
		}

		meshNode.primitiveNodes[primitiveIdx] = primitiveNode;
	}
}

/* Dispatches to the node-specialized processing function */
static void process(Scene& scene, const cgltf_node& cgltfNode)
{
	glm::mat4 nodeMat;
	cgltf_node_transform_world(&cgltfNode, glm::value_ptr(nodeMat));

	static std::unordered_map<cgltf_mesh*, size_t> visitedGltfMeshNodes;

	if (cgltfNode.mesh)
	{
		auto ite = visitedGltfMeshNodes.find(cgltfNode.mesh);
		if (ite == visitedGltfMeshNodes.end())
		{
			size_t meshNodeIndex = scene.meshNodes.size();
			MeshNode& meshNode = scene.meshNodes.emplace_back(MeshNode());
			meshNode.nodeIndex = meshNodeIndex;
			meshNode.name = cgltfNode.name ? cgltfNode.name : "Mesh_" + std::to_string(meshNode.nodeIndex);
			s_GeometryData.push_back(GeometryData());
			cgltf_node_transform_world(&cgltfNode, glm::value_ptr(meshNode.worldMatrix));
			processMeshNode(scene, meshNode, *cgltfNode.mesh);
			visitedGltfMeshNodes[cgltfNode.mesh] = meshNodeIndex;
		}
		else
		{
			MeshNode& meshNode = scene.meshNodes[ite->second];
			cgltf_node_transform_world(&cgltfNode, glm::value_ptr(meshNode.worldMatrix));
			processMeshNode(scene, meshNode, *cgltfNode.mesh);
		}
	}

	if (cgltfNode.camera)
	{

	}

	if (cgltfNode.skin)
	{

	}

	if (cgltfNode.light)
	{

	}

	if (cgltfNode.weights)
	{
		
	}
}

static void traverse(Scene& model, const cgltf_node& cgltfNode)
{
	process(model, cgltfNode);

	for (size_t i = 0; i < cgltfNode.children_count; i++)
	{
		traverse(model, *cgltfNode.children[i]);
	}
}

static std::vector<Image> images;
void loadImages(std::string textureDirectory, cgltf_texture* gltfTextures, uint32_t textureCount)
{
	/* The image files */
	images.resize(textureCount + 1);

	double start = Timer::getTime();

	/* Default image */
	images[0].loadFromFile(GenericUtils::getWorkingDirectoryPath() + "/Assets/Images/" + "default.png");

	std::vector<std::future<void>> futuresLoadImages;

	for (uint32_t i = 0; i < textureCount; i++)
	{
		s_cgltfTextureToTextureInfo[&gltfTextures[i]].id = i + 1;

		std::future<void> f;

		if (gltfTextures[i].image->uri)
		{
			f = std::async(std::launch::async, &Image::loadFromFile, std::ref(images[i + 1]), textureDirectory + gltfTextures[i].image->uri);
		}
		else if (gltfTextures[i].image->buffer_view && gltfTextures[i].image->buffer_view->buffer->data)
		{
			size_t offsetBytes = gltfTextures[i].image->buffer_view->offset;
			size_t sizeBytes = gltfTextures[i].image->buffer_view->size;
			unsigned char* imageData = static_cast<unsigned char*>(gltfTextures[i].image->buffer_view->buffer->data);
			f = std::async(std::launch::async, &Image::loadFromMemory, std::ref(images[i + 1]), imageData + offsetBytes, sizeBytes);
		}

		futuresLoadImages.push_back(std::move(f));
	}
	for (size_t i = 0; i < futuresLoadImages.size(); i++)
	{
		futuresLoadImages[i].get();
		LOG_DEBUG("Texture {} Dims = ({}x{}x{})", i, images[i].imageInfo.width, images[i].imageInfo.height, images[i].imageInfo.channels);
	}
	double end = Timer::getTime();

	LOG_INFO("Load images took {} s", end - start);
}

void Scene::createTextures(RenderBackend& renderBackend, cgltf_texture* gltfTextures, uint32_t textureCount)
{
	/* Create textures */
	textures.resize(textureCount + 1);

	/* Fallback texture */
	textures[0].debugName = "Fallback Texture";
	textures[0].desc.width = (uint32_t)images[0].imageInfo.width;
	textures[0].desc.height = (uint32_t)images[0].imageInfo.height;
	textures[0].desc.format = Format::R8G8B8A8_UNORM;
	textures[0].desc.imageLayout = ImageLayout::UNDEFINED;
	textures[0].desc.imageAspect = ImageAspect::ASPECT_COLOR;
	textures[0].desc.imageType = ImageType::TEXTURE_2D;
	textures[0].desc.imageUsage = ImageUsage::USAGE_SAMPLED;
	renderBackend.createTexture(textures[0], images[0].getDataPtr(), images[0].getSizeBytes(), false);

	/* Create the API texture objects */
	for (size_t i = 0; i < textureCount; i++)
	{
		textures[i+1].desc =
		{
			.width = (uint32_t)images[i + 1].imageInfo.width,
			.height = (uint32_t)images[i + 1].imageInfo.height,
			.format = s_cgltfTextureToTextureInfo.at(&gltfTextures[i]).GetFormat(),
			.imageLayout = ImageLayout::UNDEFINED,
			.imageAspect = ImageAspect::ASPECT_COLOR,
			.imageType = ImageType::TEXTURE_2D,
			.imageUsage = ImageUsage::USAGE_SAMPLED
		};

		renderBackend.createTexture(textures[i + 1], images[i + 1].getDataPtr(), images[i + 1].getSizeBytes(), true);
	}

	images.clear();
}

void Scene::createMeshes(RenderBackend& renderBackend)
{
	for (MeshNode& meshNode : meshNodes)
	{
		meshNode.meshIndex = meshes.size();
		Mesh& mesh = meshes.emplace_back(Mesh());
		GeometryData& geometry = s_GeometryData[meshNode.meshIndex];
		mesh.createFromData<Vertex_PosNormalTexCoord::Element>(renderBackend, geometry.vertices, geometry.indices, geometry.triangles, meshNode.worldMatrix);
		geometry.clear();
	}
}

void Scene::createDescriptorSet(RenderBackend& renderBackend)
{
	/* Scene materials */
	DescriptorBinding materialDataBinding;
	materialDataBinding.debugName = "Mesh Materials Storage Buffer Binding";
	materialDataBinding.bindingNumber = 0;
	materialDataBinding.descriptorCount = 1;
	materialDataBinding.descriptorType = DescriptorType::STORAGE_BUFFER;
	materialDataBinding.shaderStages = ShaderStage::SHADER_STAGE_FRAGMENT;

	/* Scene textures */
	DescriptorBinding textureDataBinding;
	textureDataBinding.debugName = "(Bindless) Textures Descriptor Array Binding";
	textureDataBinding.bindingNumber = 1;
	textureDataBinding.descriptorCount = textures.size();
	textureDataBinding.descriptorType = DescriptorType::COMBINED_IMAGE_SAMPLER;
	textureDataBinding.shaderStages = ShaderStage::SHADER_STAGE_FRAGMENT;

	m_SceneDescriptorSetLayout.bindings =
	{
		materialDataBinding,
		textureDataBinding,
	};

	renderBackend.createDescriptorSetLayout(m_SceneDescriptorSetLayout);

	/* Create scene materials buffer */
	size_t materialCount = materials.empty() ? 1 : materials.size();
	m_MaterialsGPUBuffer.debugName = "Scene Materials Storage Buffer";
	m_MaterialsGPUBuffer.desc.usageFlags = BufferDesc::Usage::STORAGE_BUFFER;
	m_MaterialsGPUBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_DEVICE_LOCAL;
	m_MaterialsGPUBuffer.desc.sizeBytes = sizeof(Material) * materialCount;

	if (materials.empty())
	{
		renderBackend.createBuffer(m_MaterialsGPUBuffer, &m_DefaultMaterial, sizeof(Material));
	}
	else
	{
		renderBackend.createBuffer(m_MaterialsGPUBuffer, materials.data(), sizeof(Material) * materialCount);
	}
	

	m_SceneDescriptorSet.desc.layout = m_SceneDescriptorSetLayout;
	m_SceneDescriptorSet.desc.layout.bindings[0].bufferDescriptorData = { { m_MaterialsGPUBuffer.gfxApiResourceHandle, 0, m_MaterialsGPUBuffer.desc.sizeBytes } };

	/* Update scene textures descriptor array */
	m_SceneDescriptorSet.desc.layout.bindings[1].imageDescriptorData.resize(textures.size());
	for (size_t i = 0; i < textures.size(); i++)
	{
		m_SceneDescriptorSet.desc.layout.bindings[1].imageDescriptorData[i].imageHandle = textures[i].gfxApiResourceHandle;
		m_SceneDescriptorSet.desc.layout.bindings[1].imageDescriptorData[i].imageLayout = ImageLayout::SHADER_READ_ONLY;
	}

	renderBackend.createDescriptorSet(m_SceneDescriptorSet);
}

void Scene::createFromFile(RenderBackend& renderBackend, const char* filename, GLTFLoadOption loadOptions)
{
	static const std::string modelBaseFolder(GenericUtils::getWorkingDirectoryPath() + "/Assets/Models/");

	if ((loadOptions & GLTFLoadOption::LOAD_OPTION_FLIP_Y_COORD) == GLTFLoadOption::LOAD_OPTION_FLIP_Y_COORD)
	{
		m_FlipY = true;
	}

	/* Absolute path containing the model name */
	std::string fullAbsolutePath = modelBaseFolder + filename;
	/* Absolute Path of the working directory of the model file */
	m_ModelWorkingDirAbsPath = fullAbsolutePath.substr(0, fullAbsolutePath.find_last_of("/")+1);

	cgltf_options options = { 0 };
	cgltf_data* data = nullptr;
	cgltf_result result = cgltf_parse_file(&options, fullAbsolutePath.c_str(), &data);
	if (result == cgltf_result_success)
	{
		result = cgltf_load_buffers(&options, data, (modelBaseFolder + filename).c_str());

		/* Create API objects (Textures, Descriptor sets ...) */
		loadImages(m_ModelWorkingDirAbsPath, data->textures, data->textures_count);
		createMaterials(renderBackend, data->materials, data->materials_count);
		createTextures(renderBackend, data->textures, data->textures_count);
		createDescriptorSet(renderBackend);

		/* Load nodes */
		if (result == cgltf_result_success)
		{
			for (size_t i = 0; i < data->nodes_count; i++)
			{
				traverse(*this, data->nodes[i]);
			}
		}

		cgltf_free(data);
	}
	else
	{
		LOG_ERROR("[GLTFModel::createFromFile] Could not parse file : {} (error : {})", fullAbsolutePath, (int)result);
	}

	createMeshes(renderBackend);

	printSceneStats();
}

void Scene::printSceneStats()
{
	LOG_DEBUG("=== SCENE STATS ===");
	LOG_DEBUG("{} meshes", meshes.size());
	LOG_DEBUG("{} aabbs", aabbs.size());
	LOG_DEBUG("{} materials", materials.size());
	LOG_DEBUG("{} textures", textures.size());
	LOG_DEBUG("=== SCENE STATS ===");
}

void Scene::draw(RenderBackend& renderBackend, const DescriptorSet& frameDescriptorSet, const GraphicsPipeline& pipeline, CommandBuffer cmdBuffer)
{
	/*
		Descriptor Set 0 : Per Frame info (current frame camera view, projection etc..)
		Descriptor Set 1 : Per Mesh info (current mesh instance info etc..)
		Descriptor Set 2 : Per Scene info (current scene materials, textures etc ..)
	*/

	/* Bind global descriptor set for materials, textures that will be indexed into by the different primitives */
	renderBackend.bindDescriptorSet(cmdBuffer, 2, pipeline, m_SceneDescriptorSet);

	for (MeshNode& meshNode : meshNodes)
	{
		Mesh& mesh = meshes[meshNode.meshIndex];
		renderBackend.bindDescriptorSet(cmdBuffer, 0, pipeline, frameDescriptorSet);
		renderBackend.bindDescriptorSet(cmdBuffer, 1, pipeline, mesh.getDescriptorSet());
		renderBackend.bindVertexBuffer(cmdBuffer, mesh.getVertexBuffer());
		renderBackend.bindIndexBuffer(cmdBuffer, mesh.getIndexBuffer());

		for (const PrimitiveNode& primitive : meshNode.primitiveNodes)
		{
			PrimitiveNode::PushConstant primitivePushConstant;
			primitivePushConstant.materialId = primitive.materialId;
			primitivePushConstant.debugColor = primitive.debugColor;
			primitivePushConstant.worldMatrix = primitive.worldMatrix;
			renderBackend.pushConstants(cmdBuffer, pipeline, (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT), 0, sizeof(PrimitiveNode::PushConstant), &primitivePushConstant);
			renderBackend.drawIndexed(primitive.indexCount, mesh.getInstanceCount(), primitive.firstIndex, 0);
		}
	}

	/* Draw debug meshes */
	for (MeshNode& mesh : meshNodes)
	{
		renderBackend.bindPipeline(cmdBuffer, DebugLineRenderer::getGraphicsPipeline());

		for (const PrimitiveNode& primitive : mesh.primitiveNodes)
		{
			renderBackend.setPolygonMode(cmdBuffer, PolygonMode::FILL);
			renderBackend.bindDescriptorSet(cmdBuffer, 0, DebugLineRenderer::getGraphicsPipeline(), frameDescriptorSet);
			renderBackend.bindDescriptorSet(cmdBuffer, 1, DebugLineRenderer::getGraphicsPipeline(), DebugLineRenderer::getMesh(DebugMeshType::UNIT_CUBE).getDescriptorSet());

			const AABB& aabb = aabbs[primitive.aabbIndex];

			glm::mat4 T = glm::translate(glm::identity<glm::mat4>(), (aabb.pMax + aabb.pMin) * 0.5f);
			glm::mat4 S = glm::scale(glm::identity<glm::mat4>(), aabb.pMax - aabb.pMin);

			DebugLineRenderer::draw(DebugMeshType::UNIT_CUBE, T*S, glm::vec4(1.0f, 1.0f, 0.0f, 1.0f), renderBackend, cmdBuffer);
		}
	}
}

void Scene::createMaterials(RenderBackend& renderBackend, cgltf_material* cgltfMaterials, size_t cgltfMaterialsCount)
{
	materials.resize(cgltfMaterialsCount);

	for (size_t materialId = 0; materialId < cgltfMaterialsCount; materialId++)
	{
		Material& material = materials[materialId];

		cgltf_material * const gltfMaterial = &cgltfMaterials[materialId];

		if (gltfMaterial->has_pbr_metallic_roughness)
		{
			/* Material may not have textures; only colors for example */
			if (gltfMaterial->pbr_metallic_roughness.base_color_texture.texture)
			{
				material.baseColorTexId = s_cgltfTextureToTextureInfo.at(gltfMaterial->pbr_metallic_roughness.base_color_texture.texture).id;
				s_cgltfTextureToTextureInfo.at(gltfMaterial->pbr_metallic_roughness.base_color_texture.texture).textureType = GltfTextureInfo::TextureType::BASE_COLOR;
			}

			if (gltfMaterial->pbr_metallic_roughness.metallic_roughness_texture.texture)
			{
				material.metallicRoughnessTexId = s_cgltfTextureToTextureInfo.at(gltfMaterial->pbr_metallic_roughness.metallic_roughness_texture.texture).id;
				s_cgltfTextureToTextureInfo.at(gltfMaterial->pbr_metallic_roughness.metallic_roughness_texture.texture).textureType = GltfTextureInfo::TextureType::METALLIC_ROUGHNESS;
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
			material.emissiveTexId = s_cgltfTextureToTextureInfo.at(gltfMaterial->emissive_texture.texture).id;
			s_cgltfTextureToTextureInfo.at(gltfMaterial->emissive_texture.texture).textureType = GltfTextureInfo::TextureType::EMISSIVE;
		}

		if (gltfMaterial->normal_texture.texture)
		{
			material.normalTexId = s_cgltfTextureToTextureInfo.at(gltfMaterial->normal_texture.texture).id;
			s_cgltfTextureToTextureInfo.at(gltfMaterial->normal_texture.texture).textureType = GltfTextureInfo::TextureType::NORMAL;
		}

		//material.emissiveColor[0] = gltfMaterial->emissive_factor[0];
		//material.emissiveColor[1] = gltfMaterial->emissive_factor[1];
		//material.emissiveColor[2] = gltfMaterial->emissive_factor[2];
		//material.emissiveStrength = static_cast<float>(gltfMaterial->emissive_strength.emissive_strength);

		///* Other material properties */
		//material.unlit = gltfMaterial->unlit;
		//material.doubleSided = gltfMaterial->double_sided;

		s_cgltfMaterialToMaterial[gltfMaterial] = material;
		s_cgltfMaterialToMaterialId[gltfMaterial] = materialId;
	}
}
