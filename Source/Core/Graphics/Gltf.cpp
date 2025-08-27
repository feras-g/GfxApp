#include "Gltf.hpp"

#define CGLTF_IMPLEMENTATION
#include <ThirdParty/cgltf/cgltf.h>

#include <string>
#include <unordered_set>
#include <future>
#include <fstream>

#include <Core/Graphics/Model.hpp>
#include <Core/Graphics/VertexDesc.hpp>
#include <Core/Graphics/Sampler.hpp>
#include <Core/Image.h>
#include <Core/Graphics/Triangle.hpp>
#include <Core/Graphics/MeshPrimitive.hpp>
#include <Core/Graphics/Texture.hpp>
#include <Core/Graphics/Model.hpp>
#include <Core/Graphics/ShaderDefinitions/Material.h>
#include <Core/Graphics/Animation.hpp>
#include <Core/Graphics/RenderBackends/RenderBackend.h>
#include <Core/EngineConfig.hpp>
#include <Core/Graphics/Mesh.h>
#include <glm/gtc/type_ptr.hpp>
#include <Core/Graphics/LightingManager.hpp>
#include <Core/Graphics/Scene.hpp>

/* Temporary mesh geometry data filled during node traversal, used at mesh creation time, deleted after. */
struct MeshGeometryData
{
	std::vector<uint32_t> indices;
	std::vector<TriangleIndices> triangles;
	std::vector<MeshPrimitive> primitives;

	std::vector<glm::vec3> positions;
	std::vector<glm::vec3> normals;
	std::vector<glm::vec2> texcoord_0;
	std::vector<glm::vec2> texcoord_1;
	std::vector<glm::vec4> skinWeights;
	std::vector<glm::vec4> skinJointIndices;

	SceneNode* node = nullptr;

	void clear()
	{
		indices.clear();
		triangles.clear();
		positions.clear();
		normals.clear();
		texcoord_0.clear();
		texcoord_1.clear();
		skinWeights.clear();
		skinJointIndices.clear();
	}
};

/* Additional information about a cgltf_texture gathered from processing the different gltf nodes : which format, sampler to use etc ... */
struct TextureInfo
{
	int id = -1;
	std::string name = "Invalid Texture";
	enum class Type
	{
		BASE_COLOR,
		NORMAL,
		EMISSIVE,
		METALLIC_ROUGHNESS,
		SPECULAR,
		CLEARCOAT,
		INVALID,
	} textureType = Type::INVALID;
	
	Sampler sampler;
};

Sampler GetSampler(RenderBackend& renderBackend, cgltf_sampler* pSampler)
{
	// https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#textures
	Sampler sampler;

	if (nullptr == pSampler)
	{
		// https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#textures
		// When texture.sampler is undefined, a sampler with repeat wrapping (in both directions) and auto filtering MUST be used.
		sampler.debugName = "GLTF Default Sampler";
		sampler.desc.filtering.minFilter = TexelFilter::LINEAR;
		sampler.desc.filtering.magFilter = TexelFilter::LINEAR;
		sampler.desc.filtering.mipFilter = TexelFilter::LINEAR;
		sampler.desc.addressMode.U = SamplerAddressMode::REPEAT;
		sampler.desc.addressMode.V = SamplerAddressMode::REPEAT;
		sampler.desc.addressMode.W = SamplerAddressMode::REPEAT;
	}
	else
	{
		sampler.debugName = "GLTF Sampler";
		sampler.desc.addressMode.W = SamplerAddressMode::REPEAT;
		sampler.desc.filtering.mipFilter = TexelFilter::LINEAR;

		// https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#_sampler_magfilter
		if (pSampler->mag_filter == 9728)
		{
			sampler.desc.filtering.magFilter = TexelFilter::NEAREST;
		}
		else if (pSampler->mag_filter == 9729)
		{
			sampler.desc.filtering.magFilter = TexelFilter::LINEAR;
		}

		// https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#_sampler_minfilter
		switch (pSampler->min_filter)
		{
		case 9728:
		{
			sampler.desc.filtering.minFilter = TexelFilter::NEAREST;
		}
		break;
		case 9729:
		{
			sampler.desc.filtering.minFilter = TexelFilter::LINEAR;
		}
		break;
		case 9984:
		{
			sampler.desc.filtering.minFilter = TexelFilter::NEAREST;
			sampler.desc.filtering.mipFilter = TexelFilter::NEAREST;
		}
		break;
		case 9985:
		{
			sampler.desc.filtering.minFilter = TexelFilter::LINEAR;
			sampler.desc.filtering.mipFilter = TexelFilter::NEAREST;
		}
		break;
		case 9986:
		{
			sampler.desc.filtering.minFilter = TexelFilter::NEAREST;
			sampler.desc.filtering.mipFilter = TexelFilter::LINEAR;
		}
		break;
		case 9987:
		{
			sampler.desc.filtering.minFilter = TexelFilter::LINEAR;
			sampler.desc.filtering.mipFilter = TexelFilter::LINEAR;
		}
		break;
		}

		// https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#_sampler_wraps
		if (pSampler->wrap_s == 33071)
		{
			sampler.desc.addressMode.U = SamplerAddressMode::CLAMP_TO_EDGE;
		}
		else if (pSampler->wrap_s == 33648)
		{
			sampler.desc.addressMode.U = SamplerAddressMode::MIRRORED_REPEAT;
		}
		else if (pSampler->wrap_s == 10497)
		{
			sampler.desc.addressMode.U = SamplerAddressMode::REPEAT;
		}
		// https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#_sampler_wrapt
		if (pSampler->wrap_t == 33071)
		{
			sampler.desc.addressMode.V = SamplerAddressMode::CLAMP_TO_EDGE;
		}
		else if (pSampler->wrap_t == 33648)
		{
			sampler.desc.addressMode.V = SamplerAddressMode::MIRRORED_REPEAT;
		}
		else if (pSampler->wrap_t == 10497)
		{
			sampler.desc.addressMode.V = SamplerAddressMode::REPEAT;
		}
	}

	renderBackend.GetOrCreateSampler(sampler);

	return sampler;
}

static std::unordered_map<cgltf_texture*, TextureInfo> s_cgltfTextureToTextureInfo;
static std::unordered_map<cgltf_material*, Material> s_cgltfMaterialToMaterial; // Maps a cgltf_material pointer to the create Material object (useful to avoid create multiple time the same material)
static std::unordered_map<cgltf_material*, size_t> s_cgltfMaterialToMaterialId;
static std::unordered_map<cgltf_node const *, std::shared_ptr<SceneNode>> s_cgltfNodeToSceneNodeIndex; /* SceneNode index into the scene's node array */
static std::vector<Image> s_Images;
static std::vector<MeshGeometryData> s_MeshGeometryData;
static SceneNode* s_RootNode;

/*
	Returns a pointer to the SceneNode object corresponding to the passed cgltf_node.
*/
static std::shared_ptr<SceneNode> GetSceneNodeFromGltfNode(cgltf_node const& cgltfNode)
{
	return s_cgltfNodeToSceneNodeIndex.at(&cgltfNode);
}

static void LoadGltfImages(std::string textureDirectory, cgltf_texture* gltfTextures, uint32_t textureCount);
static void CreateMeshSceneNode(std::shared_ptr<SceneNode> pNode, MeshGeometryData& geometry, const cgltf_node& cgltfNode);
static void DestroyStaticResources();

bool GLTFImporter::LoadModelFromFile(RenderBackend& renderBackend, Scene& scene, Model& model, const char* filename)
{
	static const std::string modelBaseFolder(EngineConfig::getAssetsBasePath() + "/Models/");

	/* Absolute path containing the model name */
	std::string fullAbsolutePath = modelBaseFolder + filename;

	std::ifstream f(fullAbsolutePath.c_str());
	if (not f.good())
	{
		LOG_ERROR("Error GLTFScene::createFromFile : {} ({})", strerror(errno), fullAbsolutePath.c_str());
		return false;
	}
	
	{
		/* Absolute Path of the working directory of the model file */
		std::string workingDirAbsPath = fullAbsolutePath.substr(0, fullAbsolutePath.find_last_of("/") + 1);

		cgltf_options options {};
		cgltf_data* data = nullptr;
		cgltf_result result = cgltf_parse_file(&options, fullAbsolutePath.c_str(), &data);
		if (result == cgltf_result_success)
		{
			result = cgltf_load_buffers(&options, data, (modelBaseFolder + filename).c_str());

			LOG_DEBUG("Loading GLTF model : {}", filename);
			LOG_DEBUG("Meshes count : {}", data->meshes_count);
			LOG_DEBUG("Cameras count : {}", data->cameras_count);
			LOG_DEBUG("Materials count : {}", data->materials_count);
			LOG_DEBUG("Animations count : {}", data->animations_count);
			LOG_DEBUG("Nodes count : {}", data->nodes_count);

			/* Create API objects (Textures, Descriptor sets ...) */
			LoadGltfImages(workingDirAbsPath, data->textures, (uint32_t)data->textures_count);
			CreateMaterials(renderBackend, model, data->materials, (uint32_t)data->materials_count);
			CreateTextures(renderBackend, model, data->textures, (uint32_t)data->textures_count);

			/*
				Links cgltf_node* -> SceneNode*
			*/
			for (size_t i = 0; i < data->nodes_count; i++)
			{
				cgltf_node& cgltfNode = data->nodes[i];
				std::shared_ptr<SceneNode> node = std::make_shared<SceneNode>("");

				scene.AddNode(node);

				if (cgltfNode.parent == nullptr)
				{
					model.SetRootNode(node);
				}

				s_cgltfNodeToSceneNodeIndex[&data->nodes[i]] = node;
			}

			/* Traverse cgltf_nodes to populate SceneNode array with data */
			if (result == cgltf_result_success)
			{
				for (size_t sceneIdx = 0; sceneIdx < data->scenes_count; sceneIdx++)
				{
					for (size_t nodeIdx = 0; nodeIdx < data->scene[sceneIdx].nodes_count; nodeIdx++)
					{
						TraverseGltfNodes(scene, model, *data->scene[sceneIdx].nodes[nodeIdx], 0);
					}
				}
			}

			CreateAnimations(scene, model, data->animations, (uint32_t)data->animations_count);

			cgltf_free(data);
		}
		else
		{
			LOG_ERROR("[GLTFModel::createFromFile] Could not parse file : {} (error : {})", fullAbsolutePath, (int)result);
			return false;
		}

		model.CreateSkinnedMeshDescriptorSet(renderBackend);
		CreateMeshes(renderBackend, model);
		DestroyStaticResources();
	}

	return true;
}

void GLTFImporter::CreateTextures(RenderBackend& renderBackend, Model& model, cgltf_texture* gltfTextures, uint32_t textureCount)
{
	/* Create textures */
	std::vector<Texture>& textures = model.m_Textures;

	textures.resize(textureCount);

	/* Create the API texture objects */
	for (size_t i = 0; i < s_Images.size(); i++)
	{
		Format format = Format::R8G8B8A8_UNORM;

		switch (s_Images[i].imageInfo.channels)
		{
		case 1:
			format = Format::R8_UNORM;
			break;
		case 2:
			format = Format::R8G8_UNORM;
			break;
		case 3:
			format = Format::R8G8B8A8_UNORM;
			break;
		case 4:
			format = Format::R8G8B8A8_UNORM;
			break;
		}

		const TextureInfo& textureInfo = s_cgltfTextureToTextureInfo.at(&gltfTextures[i]);
		textures[i].debugName = textureInfo.name.c_str();
		textures[i].desc =
		{
			.width = (uint32_t)s_Images[i].imageInfo.width,
			.height = (uint32_t)s_Images[i].imageInfo.height,
			.format = format,
			.imageLayout = ImageLayout::UNDEFINED,
			.imageAspect = ImageAspect::ASPECT_COLOR,
			.imageType = ImageType::TEXTURE_2D,
			.imageUsage = ImageUsage::USAGE_SAMPLED
		};

		if (!textureInfo.sampler.IsValid())
		{
			textures[i].sampler = GetSampler(renderBackend, nullptr);
		}
		else
		{
			textures[i].sampler = textureInfo.sampler;
		}

		renderBackend.CreateTexture(textures[i], s_Images[i].GetDataPtr(), s_Images[i].GetSizeBytes(), true);
	}

	s_Images.clear();
}

void GLTFImporter::CreateMeshes(RenderBackend& renderBackend, Model& model)
{
	std::vector<Texture>& textures = model.m_Textures;
	std::vector<Material>& materials = model.m_Materials;
	std::vector<Mesh>& meshes = model.m_Meshes;

	Buffer& materialsGPUBuffer = *model.m_MaterialsGPUBuffer;

	/* Create materials and texture descriptors */
	size_t materialCount = materials.empty() ? 1 : materials.size();
	materialsGPUBuffer.debugName = "Scene Materials";
	materialsGPUBuffer.desc.usageFlags = BufferUsage::BU_STORAGE_BUFFER;
	materialsGPUBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_DEVICE_LOCAL;
	materialsGPUBuffer.desc.sizeBytes = (uint32_t)(sizeof(Material) * materialCount);

	static Material defaultMaterial;

	if (materials.empty())
	{
		renderBackend.CreateBuffer(materialsGPUBuffer, &defaultMaterial, sizeof(Material));
	}
	else
	{
		renderBackend.CreateBuffer(materialsGPUBuffer, materials.data(), sizeof(Material) * materialCount);
	}

	std::vector<ImageDescriptor> textureDescriptorsArray(textures.size());
	for (size_t i = 0; i < textures.size(); i++)
	{
		textureDescriptorsArray[i].imageHandle = textures[i].GetGfxApiResourceHandle();
		textureDescriptorsArray[i].imageLayout = ImageLayout::SHADER_READ_ONLY;
		textureDescriptorsArray[i].sampler = textures[i].sampler;
	}
	BufferDescriptor materialsBufferDescriptor = { materialsGPUBuffer.GetGfxApiResourceHandle(), 0, materialsGPUBuffer.desc.sizeBytes };

	/* Create mesh */
	static int meshCount = 0;
	
	meshes.resize(s_MeshGeometryData.size());
	for (size_t meshIdx = 0; meshIdx < s_MeshGeometryData.size(); meshIdx++)
	{
		Mesh& mesh = meshes[meshIdx];
		MeshGeometryData& geometryData = s_MeshGeometryData[meshIdx];

		std::string name = "GLTF Mesh #" + std::to_string(meshCount++) + " ";

		if (geometryData.skinJointIndices.size() > 0)
		{
			std::vector<SkinnedMeshVertex::Element> skinnedMeshVertices(geometryData.positions.size());

			for (size_t i = 0; i < skinnedMeshVertices.size(); i++)
			{
				skinnedMeshVertices[i].position = geometryData.positions[i];
				skinnedMeshVertices[i].normal = geometryData.normals[i];
				skinnedMeshVertices[i].texcoord = geometryData.texcoord_0[i];
				skinnedMeshVertices[i].weights = geometryData.skinWeights[i];
				skinnedMeshVertices[i].jointIndices = geometryData.skinJointIndices[i];
			}

			mesh.CreateFromData<SkinnedMeshVertex::Element>(renderBackend, name, skinnedMeshVertices, geometryData.indices, geometryData.triangles, geometryData.primitives);
		}
		else
		{
			std::vector<StaticMeshVertex::Element> staticMeshVertices(geometryData.positions.size());

			for (size_t i = 0; i < staticMeshVertices.size(); i++)
			{
				staticMeshVertices[i].position = geometryData.positions[i];
				staticMeshVertices[i].normal = geometryData.normals[i];
				staticMeshVertices[i].texcoord_0 = geometryData.texcoord_0[i];
				//staticMeshVertices[i].texcoord_1 = geometryData.texcoord_1[i];
			}

			mesh.CreateFromData<StaticMeshVertex::Element>(renderBackend, name, staticMeshVertices, geometryData.indices, geometryData.triangles, geometryData.primitives);
		}

		mesh.SetMaterialAndTextureDescriptors(renderBackend, materialsBufferDescriptor, textureDescriptorsArray);

		if (geometryData.node)
		{
			geometryData.node->m_Mesh = &mesh;
		}
	}
	
	s_MeshGeometryData.clear();
}

void GLTFImporter::CreateMaterials(RenderBackend& renderBackend, Model& model, cgltf_material* cgltfMaterials, size_t cgltfMaterialsCount)
{
	std::vector<Material>& materials = model.m_Materials;
	std::vector<std::string>& materialNames = model.m_MaterialNames;

	materials.resize(cgltfMaterialsCount);
	materialNames.resize(cgltfMaterialsCount);

	for (size_t materialId = 0; materialId < cgltfMaterialsCount; materialId++)
	{
		Material& material = materials[materialId];
		cgltf_material * const gltfMaterial = &cgltfMaterials[materialId];

		materialNames[materialId] = gltfMaterial->name ? gltfMaterial->name : "Unnamed Material " + std::to_string(materialId);

		if (gltfMaterial->has_pbr_metallic_roughness)
		{
			/* Material may not have textures; only colors for example */
			if (s_cgltfTextureToTextureInfo.find(gltfMaterial->pbr_metallic_roughness.base_color_texture.texture) != s_cgltfTextureToTextureInfo.end())
			{
				cgltf_texture* pCgltfTexture = gltfMaterial->pbr_metallic_roughness.base_color_texture.texture;
				TextureInfo& textureInfo = s_cgltfTextureToTextureInfo.at(gltfMaterial->pbr_metallic_roughness.base_color_texture.texture);
				textureInfo.textureType = TextureInfo::Type::BASE_COLOR;
				textureInfo.sampler = GetSampler(renderBackend, pCgltfTexture->sampler);

				material.baseColorTexId = textureInfo.id;
				material.baseColorFactor[0] = gltfMaterial->pbr_metallic_roughness.base_color_factor[0];
				material.baseColorFactor[1] = gltfMaterial->pbr_metallic_roughness.base_color_factor[1];
				material.baseColorFactor[2] = gltfMaterial->pbr_metallic_roughness.base_color_factor[2];
				material.baseColorFactor[3] = gltfMaterial->pbr_metallic_roughness.base_color_factor[3];
			}

			if (s_cgltfTextureToTextureInfo.find(gltfMaterial->pbr_metallic_roughness.metallic_roughness_texture.texture) != s_cgltfTextureToTextureInfo.end())
			{
				cgltf_texture* pCgltfTexture = gltfMaterial->pbr_metallic_roughness.metallic_roughness_texture.texture;
				TextureInfo& textureInfo = s_cgltfTextureToTextureInfo.at(gltfMaterial->pbr_metallic_roughness.metallic_roughness_texture.texture);

				textureInfo.textureType = TextureInfo::Type::METALLIC_ROUGHNESS;
				textureInfo.sampler = GetSampler(renderBackend, pCgltfTexture->sampler);

				material.metallicRoughnessTexId = textureInfo.id;
			}

			gltfMaterial->pbr_metallic_roughness.metallic_factor;
			gltfMaterial->pbr_metallic_roughness.roughness_factor;
		}
		else if (gltfMaterial->has_pbr_specular_glossiness)
		{
			ENGINE_ASSERT_NOT_IMPLEMENTED();
			if (gltfMaterial->pbr_specular_glossiness.specular_glossiness_texture.texture)
			{

			}
		}


		// A PBR Metallic/Roughness material can also have specular texture 
		// https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#complete-model
		// https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#metal-brdf-and-dielectric-brdf

		if (s_cgltfTextureToTextureInfo.find(gltfMaterial->specular.specular_texture.texture) != s_cgltfTextureToTextureInfo.end())
		{
			cgltf_texture* pCgltfTexture = gltfMaterial->specular.specular_texture.texture;
			TextureInfo& textureInfo = s_cgltfTextureToTextureInfo.at(gltfMaterial->specular.specular_texture.texture);
			textureInfo.textureType = TextureInfo::Type::SPECULAR;
			textureInfo.sampler = GetSampler(renderBackend, pCgltfTexture->sampler);
		}

		if (s_cgltfTextureToTextureInfo.find(gltfMaterial->emissive_texture.texture) != s_cgltfTextureToTextureInfo.end())
		{
			cgltf_texture* pCgltfTexture = gltfMaterial->emissive_texture.texture;
			TextureInfo& textureInfo = s_cgltfTextureToTextureInfo.at(gltfMaterial->emissive_texture.texture);
			textureInfo.textureType = TextureInfo::Type::EMISSIVE;
			textureInfo.sampler = GetSampler(renderBackend, pCgltfTexture->sampler);
			material.emissiveTexId = textureInfo.id;
		}


		if (s_cgltfTextureToTextureInfo.find(gltfMaterial->normal_texture.texture) != s_cgltfTextureToTextureInfo.end())
		{
			cgltf_texture* pCgltfTexture = gltfMaterial->normal_texture.texture;
			TextureInfo& textureInfo = s_cgltfTextureToTextureInfo.at(gltfMaterial->normal_texture.texture);
			textureInfo.textureType = TextureInfo::Type::NORMAL;
			textureInfo.sampler = GetSampler(renderBackend, pCgltfTexture->sampler);
			material.normalTexId = textureInfo.id;
		}

		material.emissiveFactor[0] = gltfMaterial->emissive_factor[0];
		material.emissiveFactor[1] = gltfMaterial->emissive_factor[1];
		material.emissiveFactor[2] = gltfMaterial->emissive_factor[2];

		/* Other material properties */
		//material.unlit = gltfMaterial->unlit;
		//material.doubleSided = gltfMaterial->double_sided;
		//gltfMaterial->alpha_mode

		if (gltfMaterial->has_clearcoat)
		{
			/* Clearcoat intensity */
			if (s_cgltfTextureToTextureInfo.find(gltfMaterial->clearcoat.clearcoat_texture.texture) != s_cgltfTextureToTextureInfo.end())
			{
				cgltf_texture* pClearcoatTexture = gltfMaterial->clearcoat.clearcoat_texture.texture;
				TextureInfo& clearcoatTextureInfo = s_cgltfTextureToTextureInfo.at(pClearcoatTexture);
				clearcoatTextureInfo.textureType = TextureInfo::Type::CLEARCOAT;
				clearcoatTextureInfo.sampler = GetSampler(renderBackend, pClearcoatTexture->sampler);
				material.clearcoatIntensityTexId = clearcoatTextureInfo.id;
				material.clearcoatIntensityFactor = gltfMaterial->clearcoat.clearcoat_factor;
			}


			/* Clearcoat roughness */
			if (s_cgltfTextureToTextureInfo.find(gltfMaterial->clearcoat.clearcoat_roughness_texture.texture) != s_cgltfTextureToTextureInfo.end())
			{
				cgltf_texture* pClearcoatRoughnessTexture = gltfMaterial->clearcoat.clearcoat_roughness_texture.texture;
				TextureInfo& clearcoatRoughnessTextureInfo = s_cgltfTextureToTextureInfo.at(pClearcoatRoughnessTexture);
				clearcoatRoughnessTextureInfo.textureType = TextureInfo::Type::METALLIC_ROUGHNESS;
				clearcoatRoughnessTextureInfo.sampler = GetSampler(renderBackend, pClearcoatRoughnessTexture->sampler);
				material.clearcoatRoughnessTexId = clearcoatRoughnessTextureInfo.id;
				material.clearcoatRoughnessFactor = gltfMaterial->clearcoat.clearcoat_roughness_factor;
			}

			/* Clearcoat normal */
			if (s_cgltfTextureToTextureInfo.find(gltfMaterial->clearcoat.clearcoat_normal_texture.texture) != s_cgltfTextureToTextureInfo.end())
			{
				cgltf_texture* pClearcoatNormalTexture = gltfMaterial->clearcoat.clearcoat_normal_texture.texture;
				TextureInfo& clearcoatNormalTextureInfo = s_cgltfTextureToTextureInfo.at(pClearcoatNormalTexture);
				clearcoatNormalTextureInfo.textureType = TextureInfo::Type::NORMAL;
				clearcoatNormalTextureInfo.sampler = GetSampler(renderBackend, pClearcoatNormalTexture->sampler);
				material.clearcoatNormalTexId = clearcoatNormalTextureInfo.id;
			}
		}

		s_cgltfMaterialToMaterial[gltfMaterial] = material;
		s_cgltfMaterialToMaterialId[gltfMaterial] = materialId;
	}
}

/* 
 * Static helper functions
 */
static void LoadGltfImages(std::string textureDirectory, cgltf_texture* gltfTextures, uint32_t textureCount)
{
	/* The image files */
	s_Images.resize(textureCount);

	std::vector<std::future<void>> futuresLoadImages;

	for (uint32_t i = 0; i < textureCount; i++)
	{
		s_cgltfTextureToTextureInfo[&gltfTextures[i]].id = i;

		if (gltfTextures[i].image->buffer_view)
		{
			if (gltfTextures[i].image->buffer_view->name)
			{
				s_cgltfTextureToTextureInfo[&gltfTextures[i]].name = gltfTextures[i].image->buffer_view->name;
			}
		}
		else if (gltfTextures[i].image->name)
		{
			s_cgltfTextureToTextureInfo[&gltfTextures[i]].name = gltfTextures[i].image->name;
		}
		else
		{
			s_cgltfTextureToTextureInfo[&gltfTextures[i]].name = "Unnamed Texture " + std::to_string(i);
		}

		std::future<void> f;

		if (gltfTextures[i].image->uri)
		{
			f = std::async(std::launch::async, &Image::LoadFromFile, std::ref(s_Images[i]), textureDirectory + gltfTextures[i].image->uri);
			s_Images[i].LoadFromFile(textureDirectory + gltfTextures[i].image->uri);
		}
		else if (gltfTextures[i].image->buffer_view)
		{
			if (gltfTextures[i].image->buffer_view->buffer->data)
			{
				unsigned char* imageData = static_cast<unsigned char*>(gltfTextures[i].image->buffer_view->buffer->data) + gltfTextures[i].image->buffer_view->offset;
				f = std::async(std::launch::async, &Image::LoadFromMemory, std::ref(s_Images[i]), imageData, gltfTextures[i].image->buffer_view->size);
			}
		}

		futuresLoadImages.push_back(std::move(f));
	}

	for (size_t i = 0; i < futuresLoadImages.size(); i++)
	{
		futuresLoadImages[i].get();
		//LOG_INFO("Texture {} Dims = ({}x{}x{})", i, s_Images[i].imageInfo.width, s_Images[i].imageInfo.height, s_Images[i].imageInfo.channels);
	}
}

/* Has to be called after all nodes are loaded/processed */
void GLTFImporter::CreateAnimations(Scene& scene, Model& model, cgltf_animation* cgltfAnimation, uint32_t animationsCount)
{
	std::vector<AnimationData>& animations = model.m_Animations;

	static std::unordered_map<cgltf_animation_sampler const*, size_t> s_cgltfSamplerToSamplerIndex;

	animations.resize(animationsCount);
	for (uint32_t animIdx = 0; animIdx < animationsCount; animIdx++)
	{
		AnimationData& anim = animations[animIdx];

		anim.name = cgltfAnimation->name ? cgltfAnimation->name : "Animation_" + std::to_string(animIdx);

		/*
			Animation samplers hold input/output data and the type of interpolation between two outputs.
			Input/Output data describe a keyframe, where "input" is the keyframe time and "output" is the value of the transformation applied at this time.
		*/
		anim.samplers.resize(cgltfAnimation[animIdx].samplers_count);
		for (uint32_t samplerIdx = 0; samplerIdx < cgltfAnimation[animIdx].samplers_count; samplerIdx++)
		{
			const cgltf_animation_sampler& gltfAnimSampler = cgltfAnimation[animIdx].samplers[samplerIdx];

			anim.samplers[samplerIdx].keyframes.time.resize(gltfAnimSampler.input->count);
			for (int i = 0; i < gltfAnimSampler.input->count; i++)
			{
				cgltf_accessor_read_float(gltfAnimSampler.input, i, &anim.samplers[samplerIdx].keyframes.time[i], cgltf_num_components(gltfAnimSampler.input->type));
			}

			anim.samplers[samplerIdx].keyframes.value.resize(gltfAnimSampler.output->count);
			for (int i = 0; i < gltfAnimSampler.output->count; i++)
			{
				cgltf_accessor_read_float(gltfAnimSampler.output, i, &anim.samplers[samplerIdx].keyframes.value[i].x, cgltf_num_components(gltfAnimSampler.output->type));
			}

			anim.samplers[samplerIdx].interpolationType = (InterpolationType)gltfAnimSampler.interpolation;

			s_cgltfSamplerToSamplerIndex[&cgltfAnimation[animIdx].samplers[samplerIdx]] = samplerIdx;
		}

		anim.channels.resize(cgltfAnimation[animIdx].channels_count);
		for (uint32_t channelIdx = 0; channelIdx < cgltfAnimation[animIdx].channels_count; channelIdx++)
		{
			/*
				A sampler in itself only holds raw values : scalars (input time), vectors (output) and how to interpolate between them.
				Animation channels give context about :
					- The Target node : the node affected by the sampler,
					- The animation path type : how to interpret the sampler output data (is this vec3 output value corresponding to a translation, rotation or scale ?)
			*/

			cgltf_animation_channel const& gltfAnimChannel = cgltfAnimation[animIdx].channels[channelIdx];

			anim.channels[channelIdx].targetNode = GetSceneNodeFromGltfNode(*gltfAnimChannel.target_node);
			anim.channels[channelIdx].pathType = (AnimationPathType)gltfAnimChannel.target_path;
			anim.channels[channelIdx].samplerIndex = (int)s_cgltfSamplerToSamplerIndex.at(gltfAnimChannel.sampler);

			LOG_INFO("Target SceneNode Name = {}", anim.channels[channelIdx].targetNode->GetName());
		}
	}
}

static void SetSceneNodeLocalTransform(std::shared_ptr<SceneNode> pSceneNode, const cgltf_node& cgltfNode)
{
	/* Local transform */
	if (cgltfNode.has_translation)
	{
		pSceneNode->SetLocalTranslation(glm::make_vec3(cgltfNode.translation));
	}

	if (cgltfNode.has_rotation)
	{
		pSceneNode->SetLocalRotation(glm::make_quat(cgltfNode.rotation));
	}

	if (cgltfNode.has_scale)
	{
		pSceneNode->SetLocalScale(glm::make_vec3(cgltfNode.scale));
	}

	if (cgltfNode.has_matrix)
	{
		pSceneNode->SetLocalTransform(glm::make_mat4x4(cgltfNode.matrix));
	}
}

void GLTFImporter::LinkSceneNodeToParent(Scene& scene, std::shared_ptr<SceneNode> pSceneNode, Model& model, cgltf_node const *cgltfParentNode)
{
	SceneNode* parentSceneNode = nullptr;

	if (cgltfParentNode != nullptr)
	{
		parentSceneNode = GetSceneNodeFromGltfNode(*cgltfParentNode).get();
	}
	else
	{
		parentSceneNode = &scene.GetRootNode();
	}

	pSceneNode->SetParent(parentSceneNode);
	parentSceneNode->AddChild(pSceneNode);
}

static void SetSceneNodeName(std::shared_ptr<SceneNode> sceneNode, cgltf_node const & cgltfNode)
{
	static int nodeIndex = 0;
	if (cgltfNode.name)
	{
		sceneNode->SetName(cgltfNode.name);
	}
	else
	{
		std::string name = "Node_" + std::to_string(nodeIndex++);

		if (cgltfNode.mesh)
		{
			if (cgltfNode.mesh->name)
			{
				name = cgltfNode.mesh->name;
			}
		}

		else if (cgltfNode.camera)
		{
			if (cgltfNode.camera->name)
			{
				name = cgltfNode.camera->name;
			}
		}

		else if (cgltfNode.skin)
		{
			if (cgltfNode.skin->name)
			{
				name = cgltfNode.skin->name;
			}
		}

		else if (cgltfNode.light)
		{
			if (cgltfNode.light->name)
			{
				name = cgltfNode.light->name;
			}
		}

		sceneNode->SetName(name);
	}

}

void GLTFImporter::CreateSceneNodeFromGltfNode(Scene& scene, Model& model, const cgltf_node& cgltfNode, std::shared_ptr<SceneNode> pSceneNode)
{
	SetSceneNodeName(pSceneNode, cgltfNode);
	SetSceneNodeLocalTransform(pSceneNode, cgltfNode);
	LinkSceneNodeToParent(scene, pSceneNode, model, cgltfNode.parent);

	if (cgltfNode.mesh)
	{
		MeshGeometryData& meshGeometry = s_MeshGeometryData.emplace_back();
		meshGeometry.node = pSceneNode.get();
		CreateMeshSceneNode(pSceneNode, meshGeometry, cgltfNode);
	}

	if (cgltfNode.camera)
	{
	}

	if (cgltfNode.skin)
	{
		Skin& skin = model.m_Skins.emplace_back();

		for (size_t jointIdx = 0; jointIdx < cgltfNode.skin->joints_count; jointIdx++)
		{
			const cgltf_node* cgltfJointNode = cgltfNode.skin->joints[jointIdx];

			std::shared_ptr<SceneNode> pJointSceneNode = GetSceneNodeFromGltfNode(*cgltfJointNode);
			SetSceneNodeLocalTransform(pJointSceneNode, *cgltfJointNode);
			skin.jointNodes.push_back(pJointSceneNode);

			/*	To get the global transform of the current joint,
			 *  we first need to get the global transform of the parent,
			 *  then multiply it with the local transform of the current joint
			 */

			glm::mat4 globalNodeTransform;
			glm::mat4 inverseBindMatrix;

			cgltf_node_transform_world(cgltfJointNode, glm::value_ptr(globalNodeTransform));
			cgltf_accessor_read_float(cgltfNode.skin->inverse_bind_matrices, jointIdx, glm::value_ptr(inverseBindMatrix), 16);

			pJointSceneNode->SetInverseBindMatrix(inverseBindMatrix);
			pJointSceneNode->m_Joint = &model.m_Joints.emplace_back();
			pJointSceneNode->m_Joint->matrix = globalNodeTransform * pJointSceneNode->GetInverseBindMatrix();
		}
	}

	if (cgltfNode.light)
	{
		LightingManager& lightingManager = *scene.GetLightingManager();

		// https://github.com/KhronosGroup/glTF/tree/main/extensions/2.0/Khronos/KHR_lights_punctual
		glm::mat4 worldMatrix;
		cgltf_node_transform_world(&cgltfNode, glm::value_ptr(worldMatrix));

		glm::vec3 nodePosition = glm::vec3(worldMatrix[3][0], worldMatrix[3][1], worldMatrix[3][2]);

		if (cgltfNode.light->type == cgltf_light_type_point)
		{
			int index = lightingManager.AddPointLight();
			Light* pointLight = lightingManager.GetLight(index);
			if (pointLight != nullptr)
			{
				pointLight->color = glm::vec3(cgltfNode.light->color[0], cgltfNode.light->color[1], cgltfNode.light->color[2]) * cgltfNode.light->intensity;
				pointLight->radius = cgltfNode.light->range;
				pointLight->position = nodePosition;
				pSceneNode->m_Light = pointLight;
			}
		}
		else if (cgltfNode.light->type == cgltf_light_type_directional)
		{
			int index = lightingManager.AddDirectionalLight();
			Light* directionalLight = lightingManager.GetLight(index);
			directionalLight->color = glm::vec3(cgltfNode.light->color[0], cgltfNode.light->color[1], cgltfNode.light->color[2]) * cgltfNode.light->intensity;
			directionalLight->direction = -glm::normalize(glm::vec3(0, 0, 0) - nodePosition);
			pSceneNode->m_Light = directionalLight;
		}
	}

	if (cgltfNode.weights)
	{
	}
}

static void CreateMeshSceneNode(std::shared_ptr<SceneNode> pNode, MeshGeometryData& geometry, const cgltf_node& cgltfNode)
{
	const cgltf_mesh& cgltfMesh = *cgltfNode.mesh;

	glm::mat4 nodeWorldMatrix;
	cgltf_node_transform_world(&cgltfNode, glm::value_ptr(nodeWorldMatrix));
	
	geometry.primitives.resize(cgltfMesh.primitives_count);
	for (size_t subMeshIdx = 0; subMeshIdx < cgltfMesh.primitives_count; subMeshIdx++)
	{
		const cgltf_primitive& cgltfPrimitive = cgltfMesh.primitives[subMeshIdx];
		const size_t vertexOffset = geometry.positions.size();
		const size_t triangleOffset = geometry.triangles.size();

		/* Primitive information */
		MeshPrimitive& primitive = geometry.primitives[subMeshIdx];

		primitive.name = pNode->GetName();
		
		if (cgltfPrimitive.indices)
		{
			primitive.firstIndex = (uint32_t)geometry.indices.size();
			primitive.indexCount = (uint32_t)cgltfPrimitive.indices->count;

			geometry.indices.resize(geometry.indices.size() + primitive.indexCount);
			geometry.triangles.resize(triangleOffset + primitive.indexCount / 3);

			/* Index data */
			for (size_t idx = 0; idx + 2 < primitive.indexCount; idx += 3)
			{
				const uint32_t idx0 = (uint32_t)(vertexOffset + cgltf_accessor_read_index(cgltfPrimitive.indices, idx + 0));
				const uint32_t idx1 = (uint32_t)(vertexOffset + cgltf_accessor_read_index(cgltfPrimitive.indices, idx + 1));
				const uint32_t idx2 = (uint32_t)(vertexOffset + cgltf_accessor_read_index(cgltfPrimitive.indices, idx + 2));

				geometry.indices[primitive.firstIndex + idx + 0] = idx0;
				geometry.indices[primitive.firstIndex + idx + 1] = idx1;
				geometry.indices[primitive.firstIndex + idx + 2] = idx2;

				/* Store the indices forming a triangle */
				TriangleIndices& tri = geometry.triangles[triangleOffset + idx / 3];
				tri.idx0 = idx0;
				tri.idx1 = idx1;
				tri.idx2 = idx2;
			}
		}
		
		/* Vertex data */
		primitive.firstVertex = (uint32_t)vertexOffset;
		primitive.vertexCount = (uint32_t)cgltfPrimitive.attributes[0].data->count;

		/* Pre-allocate vertex data */
		geometry.positions.resize(geometry.positions.size() + primitive.vertexCount);
		geometry.normals.resize(geometry.normals.size() + primitive.vertexCount);
		geometry.texcoord_0.resize(geometry.texcoord_0.size() + primitive.vertexCount);
		//geometry.texcoord_1.resize(geometry.texcoord_1.size() + primitiveNode.vertexCount);

		if (cgltfNode.skin != nullptr)
		{
			geometry.skinJointIndices.resize(geometry.skinJointIndices.size() + primitive.vertexCount);
			geometry.skinWeights.resize(geometry.skinWeights.size() + primitive.vertexCount);
		}

		for (size_t attr = 0; attr < cgltfPrimitive.attributes_count; attr++)
		{
			const cgltf_attribute& attribute = cgltfPrimitive.attributes[attr];
			const size_t numComponents = cgltf_num_components(attribute.data->type);

			if (attribute.type == cgltf_attribute_type_position)
			{
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &geometry.positions[vertexOffset + i].x, numComponents);
					geometry.positions[vertexOffset + i] = geometry.positions[vertexOffset + i];
				}

				/* Set bounding box of this primitive */
				primitive.aabb.pMin = nodeWorldMatrix * glm::vec4(attribute.data->min[0], attribute.data->min[1], attribute.data->min[2], 1.0f);
				primitive.aabb.pMax = nodeWorldMatrix * glm::vec4(attribute.data->max[0], attribute.data->max[1], attribute.data->max[2], 1.0f);
			}
			else if (attribute.type == cgltf_attribute_type_normal)
			{
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &geometry.normals[vertexOffset + i].x, numComponents);
				}
			}
			else if (attribute.type == cgltf_attribute_type_texcoord)
			{
				if (attribute.index == 0)
				{
					for (size_t i = 0; i < attribute.data->count; i++)
					{
						cgltf_accessor_read_float(attribute.data, i, &geometry.texcoord_0[vertexOffset + i].x, numComponents);
					}
				}

				//if (attribute.index == 1)
				//{
				//	for (size_t i = 0; i < attribute.data->count; i++)
				//	{
				//		cgltf_accessor_read_float(attribute.data, i, &geometry.texcoord_1[vertexOffset + i].x, numComponents);
				//	}
				//}

			}
			else if (attribute.type == cgltf_attribute_type_weights)
			{
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &geometry.skinWeights[vertexOffset + i].x, numComponents);
				}
			}
			else if (attribute.type == cgltf_attribute_type_joints)
			{
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &geometry.skinJointIndices[vertexOffset + i].x, numComponents);
				}
			}
		}

		/* Material should already be loaded before calling processMeshNode() */
		if (cgltfPrimitive.material)
		{
			primitive.materialId = (uint32_t)s_cgltfMaterialToMaterialId.at(cgltfPrimitive.material);
		}
		else
		{
			LOG_INFO("No material");
		}
	}
}

void GLTFImporter::TraverseGltfNodes(Scene& scene, Model& model, const cgltf_node& cgltfNode, int depth)
{
	std::shared_ptr<SceneNode> pNode = GetSceneNodeFromGltfNode(cgltfNode);

	CreateSceneNodeFromGltfNode(scene, model, cgltfNode, pNode);

	for (size_t i = 0; i < cgltfNode.children_count; i++)
	{
		TraverseGltfNodes(scene, model, *cgltfNode.children[i], depth + 1);
	}
}

static void DestroyStaticResources()
{
	s_cgltfTextureToTextureInfo.clear();
	s_cgltfMaterialToMaterial.clear();
	s_cgltfMaterialToMaterialId.clear();
	s_cgltfNodeToSceneNodeIndex.clear();
	s_MeshGeometryData.clear();
	s_Images.clear();
}
