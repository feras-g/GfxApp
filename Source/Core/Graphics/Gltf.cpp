#include "Gltf.hpp"

#define CGLTF_IMPLEMENTATION
#include <ThirdParty/cgltf/cgltf.h>

#include <string>
#include <unordered_set>
#include <future>

#include <Core/Config.hpp>
#include <Core/Util/Assert.hpp>
#include <Core/Util/Logger.h>
#include <Core/Util/Timer.h>
#include <Core/Image.h>
#include <Core/Graphics/Components/RenderBackend.h>
#include <Core/Graphics/Renderers/DebugMeshes.hpp>
#include <Core/Graphics/Mesh.h>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>

/* Temporary mesh geometry data filled during node traversal, used at mesh creation time, deleted after. */
struct GeometryData
{
	std::vector<uint32_t> indices;
	std::vector<TriangleIndices> triangles;

	std::vector<glm::vec3> vertexPositions;
	std::vector<glm::vec3> vertexNormals;
	std::vector<glm::vec2> vertexTexCoords;
	std::vector<glm::vec4> vertexSkinningWeights;
	std::vector<glm::vec4> vertexSkinningJointIndices;

	void clear()
	{
		indices.clear();
		triangles.clear();
		vertexPositions.clear();
		vertexNormals.clear();
		vertexTexCoords.clear();
		vertexSkinningWeights.clear();
		vertexSkinningJointIndices.clear();
	}
};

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
		SPECULAR,
	} textureType = TextureType::INVALID;

	constexpr Format GetFormat()
	{
		//ENGINE_ASSERT(textureType != TextureType::INVALID);
		switch (textureType)
		{
		case TextureType::INVALID:
			return Format::R8G8B8A8_UNORM;
		case TextureType::BASE_COLOR:
			return Format::R8G8B8A8_UNORM;
		case TextureType::NORMAL:
			return Format::R8G8B8A8_UNORM;
		case TextureType::EMISSIVE:
			return Format::R8G8B8A8_UNORM;
		case TextureType::METALLIC_ROUGHNESS:
			return Format::R8G8B8A8_UNORM;
		case TextureType::SPECULAR:
			return Format::R8G8B8A8_UNORM;
		default:
			return Format::R8G8B8A8_UNORM;
		}
	}
};
static std::unordered_map<cgltf_texture*, GltfTextureInfo> s_cgltfTextureToTextureInfo;
static std::unordered_map<cgltf_material*, Material> s_cgltfMaterialToMaterial; // Maps a cgltf_material pointer to the create Material object (useful to avoid create multiple time the same material)
static std::unordered_map<cgltf_material*, size_t> s_cgltfMaterialToMaterialId;
static std::unordered_map<cgltf_node const *, size_t> s_cgltfNodeToNodeIndex; /* Node index into the scene's node array */
static std::vector<Image> s_Images;
static GeometryData s_GeometryData;

static void loadGltfTexturesImages(std::string textureDirectory, cgltf_texture* gltfTextures, uint32_t textureCount);
static void processGltfNode(Scene& scene, const cgltf_node& cgltfNode, Node* pNode, int depth);
static void processGltfMeshNode(Scene& scene, GltfMesh& meshNode, GeometryData& geometry, const cgltf_mesh& gltfMeshNode);
static void traverseGltfNodes(Scene& model, const cgltf_node& cgltfNode, int parentNodeIndex);
static void loadAnimations(Scene& scene, cgltf_animation* animation, uint32_t animationsCount);
static void destroyStaticResources();

void Scene::createFromFile(RenderBackend& renderBackend, const char* filename, SceneLoadOption loadOptions)
{
	static const std::string modelBaseFolder(EngineConfig::get().assetsBasePath + "/Models/");

	if ((loadOptions & SceneLoadOption::LOAD_OPTION_FLIP_Y_COORD) == SceneLoadOption::LOAD_OPTION_FLIP_Y_COORD)
	{
		m_FlipY = true;
	}

	/* Absolute path containing the model name */
	std::string fullAbsolutePath = modelBaseFolder + filename;
	/* Absolute Path of the working directory of the model file */
	m_ModelWorkingDirAbsPath = fullAbsolutePath.substr(0, fullAbsolutePath.find_last_of("/") + 1);

	cgltf_options options = { 0 };
	cgltf_data* data = nullptr;
	cgltf_result result = cgltf_parse_file(&options, fullAbsolutePath.c_str(), &data);
	if (result == cgltf_result_success)
	{
		result = cgltf_load_buffers(&options, data, (modelBaseFolder + filename).c_str());

		/* 
			Links cgltf_node* -> Node* 
		*/
		nodes.resize(data->nodes_count);
		for (size_t nodeIndex = 0; nodeIndex < data->nodes_count; nodeIndex++)
		{
			nodes[nodeIndex].nodeIndex = nodeIndex;
			s_cgltfNodeToNodeIndex[&data->nodes[nodeIndex]] = nodeIndex;
		}
		
		/* Create API objects (Textures, Descriptor sets ...) */
		loadGltfTexturesImages(m_ModelWorkingDirAbsPath, data->textures, data->textures_count);
		createMaterials(renderBackend, data->materials, data->materials_count);
		createTextures(renderBackend, data->textures, data->textures_count);

		/* Traverse cgltf_nodes to populate Node array with data */
		if (result == cgltf_result_success)
		{
			for (size_t sceneIdx = 0; sceneIdx < data->scenes_count; sceneIdx++)
			{
				for (size_t nodeIdx = 0; nodeIdx < data->scene[sceneIdx].nodes_count; nodeIdx++)
				{
					traverseGltfNodes(*this, *data->scene[sceneIdx].nodes[nodeIdx], 0);
				}
			}
		}

		loadAnimations(*this, data->animations, data->animations_count);

		cgltf_free(data);
	}
	else
	{
		LOG_ERROR("[GLTFModel::createFromFile] Could not parse file : {} (error : {})", fullAbsolutePath, (int)result);
		return;
	}

	createDescriptorSet(renderBackend);
	createSceneGlobalMesh(renderBackend);


	printSceneStats();

	destroyStaticResources();
}

glm::mat4 Scene::getGlobalMatrix(const Node& node)
{
	glm::mat4 globalMat = node.getLocalMatrix();

	int parentIdx = node.parentNodeIndex;
	while (parentIdx != -1)
	{
		globalMat = nodes[parentIdx].getLocalMatrix() * globalMat;
		parentIdx = nodes[parentIdx].parentNodeIndex;
	}

	return globalMat;
}

void Scene::createTextures(RenderBackend& renderBackend, cgltf_texture* gltfTextures, uint32_t textureCount)
{
	/* Create textures */
	textures.resize(textureCount + 1);

	/* Default texture */
	textures[0].debugName = "Fallback Texture";
	textures[0].desc.width = (uint32_t)s_Images[0].imageInfo.width;
	textures[0].desc.height = (uint32_t)s_Images[0].imageInfo.height;
	textures[0].desc.format = Format::R8G8B8A8_UNORM;
	textures[0].desc.imageLayout = ImageLayout::UNDEFINED;
	textures[0].desc.imageAspect = ImageAspect::ASPECT_COLOR;
	textures[0].desc.imageType = ImageType::TEXTURE_2D;
	textures[0].desc.imageUsage = ImageUsage::USAGE_SAMPLED;
	renderBackend.createTexture(textures[0], s_Images[0].getDataPtr(), s_Images[0].getSizeBytes(), false);

	/* Create the API texture objects */
	for (size_t i = 0; i < textureCount; i++)
	{
		textures[i+1].desc =
		{
			.width = (uint32_t)s_Images[i + 1].imageInfo.width,
			.height = (uint32_t)s_Images[i + 1].imageInfo.height,
			.format = s_cgltfTextureToTextureInfo.at(&gltfTextures[i]).GetFormat(),
			.imageLayout = ImageLayout::UNDEFINED,
			.imageAspect = ImageAspect::ASPECT_COLOR,
			.imageType = ImageType::TEXTURE_2D,
			.imageUsage = ImageUsage::USAGE_SAMPLED
		};

		renderBackend.createTexture(textures[i + 1], s_Images[i + 1].getDataPtr(), s_Images[i + 1].getSizeBytes(), true);
	}

	s_Images.clear();
}

void Scene::createSceneGlobalMesh(RenderBackend& renderBackend)
{
	if (s_GeometryData.vertexSkinningJointIndices.size() > 0)
	{
		std::vector<SkinnedMeshVertex_PosNormalTexCoord::Element> skinnedMeshVertices(s_GeometryData.vertexPositions.size());

		for (size_t i = 0; i < skinnedMeshVertices.size(); i++)
		{
			skinnedMeshVertices[i].position = s_GeometryData.vertexPositions[i];
			skinnedMeshVertices[i].normal = s_GeometryData.vertexNormals[i];
			skinnedMeshVertices[i].texcoord = s_GeometryData.vertexTexCoords[i];
			skinnedMeshVertices[i].weights = s_GeometryData.vertexSkinningWeights[i];
			skinnedMeshVertices[i].jointIndices = s_GeometryData.vertexSkinningJointIndices[i];
		}

		m_SceneGlobalMesh.createFromData<SkinnedMeshVertex_PosNormalTexCoord::Element>(renderBackend, skinnedMeshVertices, s_GeometryData.indices, s_GeometryData.triangles, glm::identity<glm::mat4>());
	}
	else
	{
		std::vector<StaticMeshVertex_PosNormalTexCoord::Element> staticMeshVertices(s_GeometryData.vertexPositions.size());

		for (size_t i = 0; i < staticMeshVertices.size(); i++)
		{
			staticMeshVertices[i].position = s_GeometryData.vertexPositions[i];
			staticMeshVertices[i].normal = s_GeometryData.vertexNormals[i];
			staticMeshVertices[i].texcoord = s_GeometryData.vertexTexCoords[i];
		}

		m_SceneGlobalMesh.createFromData<StaticMeshVertex_PosNormalTexCoord::Element>(renderBackend, staticMeshVertices, s_GeometryData.indices, s_GeometryData.triangles, glm::identity<glm::mat4>());
	}

	s_GeometryData.clear();
}

void Scene::createDescriptorSet(RenderBackend& renderBackend)
{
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

	/* 
	 *	Create descriptor set layout 
	 * 
	 *	0 : Bindless materials array
	 *	1 : Bindless textures array
	 *	2 : Mesh skinning data 
	 */

	enum Bindings
	{
		MATERIALS_BINDING_IDX = 0,
		TEXTURES_BINDING_IDX = 1,
		SKINNING_BINDING_IDX = 2,
	};

	// Mesh Materials Storage Buffer Binding
	m_SceneDescriptorSet.addBufferDescriptorBinding(DescriptorType::STORAGE_BUFFER, ShaderStage::SHADER_STAGE_FRAGMENT, 1, { { m_MaterialsGPUBuffer.gfxApiResourceHandle, 0, m_MaterialsGPUBuffer.desc.sizeBytes } });

	// (Bindless) Textures Descriptor Array Binding
	std::vector<ImageDescriptor> textureDescriptors(textures.size());
	for (size_t i = 0; i < textures.size(); i++)
	{
		textureDescriptors[i].imageHandle = textures[i].gfxApiResourceHandle;
		textureDescriptors[i].imageLayout = ImageLayout::SHADER_READ_ONLY;
	}
	m_SceneDescriptorSet.addImageDescriptorBinding(DescriptorType::COMBINED_IMAGE_SAMPLER, ShaderStage::SHADER_STAGE_FRAGMENT, (uint32_t)textures.size(), textureDescriptors);

	// Mesh skinning buffer
	if (joints.size() > 0)
	{
		m_MeshSkeletonGPUBuffer.desc.usageFlags = BufferDesc::Usage::STORAGE_BUFFER;
		m_MeshSkeletonGPUBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
		m_MeshSkeletonGPUBuffer.desc.sizeBytes = sizeof(Joint) * joints.size();
		renderBackend.createBuffer(m_MeshSkeletonGPUBuffer, joints.data(), sizeof(Joint) * joints.size());
		m_SceneDescriptorSet.addBufferDescriptorBinding(DescriptorType::STORAGE_BUFFER, ShaderStage::SHADER_STAGE_VERTEX, 1, { { m_MeshSkeletonGPUBuffer.gfxApiResourceHandle, 0, m_MeshSkeletonGPUBuffer.desc.sizeBytes } });
	}

	renderBackend.createDescriptorSet(m_SceneDescriptorSet);
}

static void printChildren(std::span<Node> nodes, Node& node, int depth)
{
	std::string spaces;
	for (int i = 0; i < depth; i++)
	{
		spaces += " ";
	}

	LOG_TRACE("{} {}", spaces.c_str(), node.name);
	for (size_t j = 0; j < node.childNodesIndices.size(); j++)
	{
		printChildren(nodes, nodes[node.childNodesIndices[j]], depth + 1);
	}
}

void Scene::printSceneStats()
{
	LOG_DEBUG("=== SCENE STATS ===");
	LOG_DEBUG("{} aabb(s)", aabbs.size());
	LOG_DEBUG("{} rootNodes(s)", rootNodeIndices.size());
	LOG_DEBUG("{} node(s)", nodes.size());
	LOG_DEBUG("{} mesh node(s)", meshes.size());
	LOG_DEBUG("{} visited node(s)", s_cgltfNodeToNodeIndex.size());
	LOG_DEBUG("{} material(s)", materials.size());
	LOG_DEBUG("{} texture(s)", textures.size());
	LOG_DEBUG("{} joint(s)", joints.size());
	LOG_DEBUG("{} animation(s)", animations.size());

	for (size_t i = 0; i < rootNodeIndices.size(); i++)
	{
		printChildren(nodes, nodes[rootNodeIndices[i]], 0);
	}

	LOG_DEBUG("=== SCENE STATS ===");
}

void Scene::drawStaticMeshes(RenderBackend& renderBackend, const DescriptorSet& frameDescriptorSet, const GraphicsPipeline& pipeline, CommandBuffer cmdBuffer)
{
	/*
		Descriptor Set 0 : Per Frame info (current frame camera view, projection etc..)
		Descriptor Set 1 : Per Mesh info (current mesh instance info etc..)
		Descriptor Set 2 : Per Scene info (current scene materials, textures etc ..)
	*/

	/* Bind global descriptor set for materials, textures that will be indexed into by the different primitives */

	Mesh& mesh = m_SceneGlobalMesh;
	renderBackend.bindDescriptorSet(cmdBuffer, 0, pipeline, frameDescriptorSet);
	renderBackend.bindDescriptorSet(cmdBuffer, 1, pipeline, mesh.getDescriptorSet());
	renderBackend.bindDescriptorSet(cmdBuffer, 2, pipeline, m_SceneDescriptorSet);

	renderBackend.bindVertexBuffer(cmdBuffer, mesh.getVertexBuffer());
	renderBackend.bindIndexBuffer(cmdBuffer, mesh.getIndexBuffer());

	for (int staticMeshIdx : staticMeshList)
	{
		for (const GltfMeshPrimitive& primitive : meshes[staticMeshIdx].primitives)
		{
			GltfMeshPrimitive::PushConstant primitivePushConstant;
			primitivePushConstant.materialId = primitive.materialId;
			primitivePushConstant.debugColor = primitive.debugColor;
			primitivePushConstant.worldMatrix = meshes[staticMeshIdx].worldMatrix;
			renderBackend.pushConstants(cmdBuffer, pipeline, (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT), 0, sizeof(GltfMeshPrimitive::PushConstant), &primitivePushConstant);
			renderBackend.drawIndexed(primitive.indexCount, mesh.getInstanceCount(), primitive.firstIndex, 0);
		}
	}

	/* Draw debug meshes */
	DebugLineRenderer::getMesh(DebugMeshType::UNIT_CUBE).clearInstances();
	for (GltfMesh& mesh : meshes)
	{
		for (const GltfMeshPrimitive& primitive : mesh.primitives)
		{
			const AABB& aabb = aabbs[primitive.aabbIndex];
			glm::mat4 T = glm::translate(glm::identity<glm::mat4>(), (aabb.pMax + aabb.pMin) * 0.5f);
			glm::mat4 S = glm::scale(glm::identity<glm::mat4>(), aabb.pMax - aabb.pMin);
			DebugLineRenderer::getMesh(DebugMeshType::UNIT_CUBE).addInstance(T * S);
		}
	}
	DebugLineRenderer::getMesh(DebugMeshType::UNIT_CUBE).updateInstanceDataGPU();

	renderBackend.bindPipeline(cmdBuffer, DebugLineRenderer::getGraphicsPipeline());
	renderBackend.bindDescriptorSet(cmdBuffer, 0, DebugLineRenderer::getGraphicsPipeline(), frameDescriptorSet);
	renderBackend.bindDescriptorSet(cmdBuffer, 1, DebugLineRenderer::getGraphicsPipeline(), DebugLineRenderer::getMesh(DebugMeshType::UNIT_CUBE).getDescriptorSet());
	DebugLineRenderer::draw(DebugMeshType::UNIT_CUBE, glm::identity<glm::mat4>(), glm::vec4(1.0f, 1.0f, 0.0f, 1.0f), renderBackend, cmdBuffer);
}

void Scene::drawSkinnedMeshes(RenderBackend& renderBackend, const DescriptorSet& frameDescriptorSet, const GraphicsPipeline& pipeline, CommandBuffer cmdBuffer)
{
	/* Bind global descriptor set for materials, textures that will be indexed into by the different primitives */

	Mesh& mesh = m_SceneGlobalMesh;
	renderBackend.bindDescriptorSet(cmdBuffer, 0, pipeline, frameDescriptorSet);
	renderBackend.bindDescriptorSet(cmdBuffer, 1, pipeline, mesh.getDescriptorSet());
	renderBackend.bindDescriptorSet(cmdBuffer, 2, pipeline, m_SceneDescriptorSet);

	renderBackend.bindVertexBuffer(cmdBuffer, mesh.getVertexBuffer());
	renderBackend.bindIndexBuffer(cmdBuffer, mesh.getIndexBuffer());

	for (int skinnedMeshIdx : skinnedMeshList)
	{
		for (const GltfMeshPrimitive& primitive : meshes[skinnedMeshIdx].primitives)
		{
			GltfMeshPrimitive::PushConstant primitivePushConstant;
			primitivePushConstant.materialId = primitive.materialId;
			primitivePushConstant.debugColor = primitive.debugColor;
			primitivePushConstant.worldMatrix = primitive.worldMatrix;
			renderBackend.pushConstants(cmdBuffer, pipeline, (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT), 0, sizeof(GltfMeshPrimitive::PushConstant), &primitivePushConstant);
			renderBackend.drawIndexed(primitive.indexCount, mesh.getInstanceCount(), primitive.firstIndex, 0);
		}
	}

	/* Draw debug meshes */
	DebugLineRenderer::getMesh(DebugMeshType::UNIT_CUBE).clearInstances();
	for (GltfMesh& mesh : meshes)
	{
		for (const GltfMeshPrimitive& primitive : mesh.primitives)
		{
			const AABB& aabb = aabbs[primitive.aabbIndex];
			glm::mat4 T = glm::translate(glm::identity<glm::mat4>(), (aabb.pMax + aabb.pMin) * 0.5f);
			glm::mat4 S = glm::scale(glm::identity<glm::mat4>(), aabb.pMax - aabb.pMin);
			DebugLineRenderer::getMesh(DebugMeshType::UNIT_CUBE).addInstance(T * S);
		}
	}
	DebugLineRenderer::getMesh(DebugMeshType::UNIT_CUBE).updateInstanceDataGPU();

	renderBackend.bindPipeline(cmdBuffer, DebugLineRenderer::getGraphicsPipeline());
	renderBackend.bindDescriptorSet(cmdBuffer, 0, DebugLineRenderer::getGraphicsPipeline(), frameDescriptorSet);
	renderBackend.bindDescriptorSet(cmdBuffer, 1, DebugLineRenderer::getGraphicsPipeline(), DebugLineRenderer::getMesh(DebugMeshType::UNIT_CUBE).getDescriptorSet());
	DebugLineRenderer::draw(DebugMeshType::UNIT_CUBE, glm::identity<glm::mat4>(), glm::vec4(1.0f, 1.0f, 0.0f, 1.0f), renderBackend, cmdBuffer);
}

void Scene::updateSkinnedMeshAnimation(RenderBackend& renderBackend, size_t animationIndex, float time)
{
	if (animations.empty())
	{
		return;
	}

	ENGINE_ASSERT(animationIndex < animations.size());

	const AnimationData& anim = animations[animationIndex];

	/* Update joints CPU data */
	for (size_t channelIdx = 0; channelIdx < anim.channels.size(); channelIdx++)
	{
		const AnimationChannel& animChannel = anim.channels[channelIdx];
		for (size_t samplerIdx = 0; samplerIdx < anim.samplers.size(); samplerIdx++)
		{
			const AnimationSampler& animSampler = anim.samplers[animChannel.samplerIndex];

			const glm::vec4 interpolatedValue = animSampler.sample(time, animChannel.pathType);
			
			if (animChannel.pathType == AnimationPathType::PATH_TRANSLATION)
			{
				nodes[animChannel.targetNodeIndex].translation = interpolatedValue;
			}
			else if (animChannel.pathType == AnimationPathType::PATH_ROTATION)
			{
				nodes[animChannel.targetNodeIndex].rotation = glm::make_quat(glm::value_ptr(interpolatedValue));
			}
			else if (animChannel.pathType == AnimationPathType::PATH_SCALE)
			{
				nodes[animChannel.targetNodeIndex].scale = interpolatedValue;
			}
		}
	}

	if (not skins.empty())
	{
		for (int jointNodeIdx : skins[0].jointNodesIndices)
		{
			updateSkinnedMeshJoint(nodes[jointNodeIdx]);
		}
	}

	/* Update joints GPU buffer */
	void* pData = renderBackend.mapBuffer(m_MeshSkeletonGPUBuffer, 0, sizeof(Joint) * joints.size());
	memcpy(pData, joints.data(), sizeof(Joint) * joints.size());
}

void Scene::updateSkinnedMeshJoint(Node& jointNode)
{
	/*	To get the global transform of the current joint,
	 *  we first need to get the global transform of the parent,
	 *  then multiply it with the local transform of the current joint
	 */

	joints[jointNode.jointIndex].jointMatrix = getGlobalMatrix(jointNode) * jointNode.inverseBindMatrix;

	for (int childIdx : jointNode.childNodesIndices)
	{
		updateSkinnedMeshJoint(nodes[childIdx]);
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
			if (gltfMaterial->pbr_specular_glossiness.specular_glossiness_texture.texture)
			{

			}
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

/* 
 * Static helper functions
 */
static void loadGltfTexturesImages(std::string textureDirectory, cgltf_texture* gltfTextures, uint32_t textureCount)
{
	/* The image files */
	s_Images.resize(textureCount + 1);

	double start = Timer::getTime();

	/* Default image */
	s_Images[0].loadFromFile(EngineConfig::get().assetsBasePath + "/Images/" + "default.png");

	std::vector<std::future<void>> futuresLoadImages;

	for (uint32_t i = 0; i < textureCount; i++)
	{
		s_cgltfTextureToTextureInfo[&gltfTextures[i]].id = i + 1;

		std::future<void> f;

		if (gltfTextures[i].image->uri)
		{
			f = std::async(std::launch::async, &Image::loadFromFile, std::ref(s_Images[i + 1]), textureDirectory + gltfTextures[i].image->uri);
		}
		else if (gltfTextures[i].image->buffer_view && gltfTextures[i].image->buffer_view->buffer->data)
		{
			size_t offsetBytes = gltfTextures[i].image->buffer_view->offset;
			size_t sizeBytes = gltfTextures[i].image->buffer_view->size;
			unsigned char* imageData = static_cast<unsigned char*>(gltfTextures[i].image->buffer_view->buffer->data);
			f = std::async(std::launch::async, &Image::loadFromMemory, std::ref(s_Images[i + 1]), imageData + offsetBytes, sizeBytes);
		}

		futuresLoadImages.push_back(std::move(f));
	}
	for (size_t i = 0; i < futuresLoadImages.size(); i++)
	{
		futuresLoadImages[i].get();
		LOG_DEBUG("Texture {} Dims = ({}x{}x{})", i, s_Images[i].imageInfo.width, s_Images[i].imageInfo.height, s_Images[i].imageInfo.channels);
	}
	double end = Timer::getTime();

	LOG_INFO("Load images took {} s", end - start);
}

/* Has to be called after all nodes are loaded/processed */
static void loadAnimations(Scene& scene, cgltf_animation* cgltfAnimation, uint32_t animationsCount)
{
	static std::unordered_map<cgltf_animation_sampler const*, size_t> s_cgltfSamplerToSamplerIndex;

	scene.animations.resize(animationsCount);
	for (uint32_t animIdx = 0; animIdx < animationsCount; animIdx++)
	{
		AnimationData& anim = scene.animations[animIdx];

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

			anim.channels[channelIdx].targetNodeIndex = s_cgltfNodeToNodeIndex.at(gltfAnimChannel.target_node);
			anim.channels[channelIdx].pathType = (AnimationPathType)gltfAnimChannel.target_path;
			anim.channels[channelIdx].samplerIndex = s_cgltfSamplerToSamplerIndex.at(gltfAnimChannel.sampler);

			LOG_INFO("Target Node Index = {}", anim.channels[channelIdx].targetNodeIndex);
		}
	}
}

static void setNodeTransform(const cgltf_node& cgltfNode, Node& node)
{
	if (cgltfNode.has_translation)
	{
		node.translation = glm::make_vec3(cgltfNode.translation);
	}

	if (cgltfNode.has_rotation)
	{
		node.rotation = glm::make_quat(cgltfNode.rotation);
	}

	if (cgltfNode.has_scale)
	{
		node.scale = glm::make_vec3(cgltfNode.scale);
	}

	if (cgltfNode.has_matrix)
	{
		node.localMatrix = glm::make_mat4x4(cgltfNode.matrix);
	}
}

/*
	Returns a pointer to the Node object corresponding to the passed cgltf_node.
*/
static Node* getNode(Scene& scene, const cgltf_node& cgltfNode)
{
	return &scene.nodes.at(s_cgltfNodeToNodeIndex.at(&cgltfNode));
}

/* Responsible of Dispatching the node type specialized processing function */
static void processGltfNode(Scene& scene, const cgltf_node& cgltfNode, Node* pNode, int depth)
{
	printf("%ull", s_GeometryData.indices.size());

	pNode->name = cgltfNode.name ? cgltfNode.name : "Node_" + std::to_string(pNode->nodeIndex);
	setNodeTransform(cgltfNode, *pNode);

	if (depth == 0)
	{
		scene.rootNodeIndices.push_back(pNode->nodeIndex);
	}

	if (cgltfNode.mesh)
	{
		GltfMesh* pMeshNode = nullptr;

		if (pNode->meshIndex == -1)
		{
			pNode->name = cgltfNode.name ? cgltfNode.name : "StaticMeshNode_" + std::to_string(pNode->nodeIndex);
			pNode->meshIndex = scene.meshes.size();
			pMeshNode = &scene.meshes.emplace_back();
			pMeshNode->isASkinnedMesh = (nullptr != cgltfNode.skin);
			cgltf_node_transform_world(&cgltfNode, glm::value_ptr(pMeshNode->worldMatrix));

			if (not pMeshNode->isASkinnedMesh)
			{
				scene.staticMeshList.push_back(pNode->meshIndex);
			}
		}
		else
		{
			pMeshNode = &scene.meshes[pNode->meshIndex];
		}

		processGltfMeshNode(scene, *pMeshNode, s_GeometryData, *cgltfNode.mesh);

	}

	if (cgltfNode.camera)
	{
		pNode->name = cgltfNode.name ? cgltfNode.name : "CameraNode_" + std::to_string(pNode->nodeIndex);
	}

	if (cgltfNode.skin)
	{
		pNode->name = cgltfNode.name ? cgltfNode.name : "SkinNode_" + std::to_string(pNode->nodeIndex);

		if (pNode->skinIndex == -1)
		{
			scene.skinnedMeshList.push_back(pNode->meshIndex);

			pNode->skinIndex = scene.skins.size();
			Skin& skin = scene.skins.emplace_back();

			for (size_t jointIdx = 0; jointIdx < cgltfNode.skin->joints_count; jointIdx++)
			{
				const cgltf_node* cgltfJointNode = cgltfNode.skin->joints[jointIdx];

				Node* pJointNode = getNode(scene, *cgltfJointNode);
				setNodeTransform(*cgltfJointNode, *pJointNode);
				skin.jointNodesIndices.push_back(pJointNode->nodeIndex);
				pJointNode->name = cgltfJointNode->name ? cgltfJointNode->name : "JointNode_" + std::to_string(jointIdx);

				if (cgltfJointNode->parent)
				{
					pJointNode->parentNodeIndex = s_cgltfNodeToNodeIndex.at(cgltfJointNode->parent);
					scene.nodes[s_cgltfNodeToNodeIndex.at(cgltfJointNode->parent)].childNodesIndices.push_back(pJointNode->nodeIndex);
				}

				/*	To get the global transform of the current joint,
				 *  we first need to get the global transform of the parent,
				 *  then multiply it with the local transform of the current joint
				 */

				glm::mat4 globalNodeTransform;
				cgltf_node_transform_world(cgltfJointNode, glm::value_ptr(globalNodeTransform));
				cgltf_accessor_read_float(cgltfNode.skin->inverse_bind_matrices, jointIdx, glm::value_ptr(pJointNode->inverseBindMatrix), 16);

				pJointNode->jointIndex = scene.joints.size();
				Joint& joint = scene.joints.emplace_back();
				joint.jointMatrix = globalNodeTransform * pJointNode->inverseBindMatrix;
			}
		}

	}

	if (cgltfNode.light)
	{
		pNode->name = cgltfNode.name ? cgltfNode.name : "LightNode_" + std::to_string(pNode->nodeIndex);
	}

	if (cgltfNode.weights)
	{
		pNode->name = cgltfNode.name ? cgltfNode.name : "WeightsNode_" + std::to_string(pNode->nodeIndex);
	}
}

static void processGltfMeshNode(Scene& scene, GltfMesh& meshNode, GeometryData& geometry, const cgltf_mesh& gltfMeshNode)
{
	const bool flipY = scene.loadFlipY();

	meshNode.primitives.resize(gltfMeshNode.primitives_count);
	for (size_t primitiveIdx = 0; primitiveIdx < gltfMeshNode.primitives_count; primitiveIdx++)
	{
		const cgltf_primitive& cgltfPrimitive = gltfMeshNode.primitives[primitiveIdx];
		const size_t vertexOffset = geometry.vertexPositions.size();
		const size_t triangleOffset = geometry.triangles.size();

		/* Primitive information */
		GltfMeshPrimitive primitiveNode;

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

		/* Pre-allocate vertex data */
		geometry.vertexPositions.resize(geometry.vertexPositions.size() + primitiveNode.vertexCount);
		geometry.vertexNormals.resize(geometry.vertexNormals.size() + primitiveNode.vertexCount);
		geometry.vertexTexCoords.resize(geometry.vertexTexCoords.size() + primitiveNode.vertexCount);

		if (meshNode.isASkinnedMesh)
		{
			geometry.vertexSkinningJointIndices.resize(geometry.vertexSkinningJointIndices.size() + primitiveNode.vertexCount);
			geometry.vertexSkinningWeights.resize(geometry.vertexSkinningWeights.size() + primitiveNode.vertexCount);
		}

		for (size_t attr = 0; attr < cgltfPrimitive.attributes_count; attr++)
		{
			const cgltf_attribute& attribute = cgltfPrimitive.attributes[attr];
			const size_t numComponents = cgltf_num_components(attribute.data->type);

			if (attribute.type == cgltf_attribute_type_position)
			{
				const cgltf_size numComponents = cgltf_num_components(attribute.data->type);
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &geometry.vertexPositions[vertexOffset + i].x, numComponents);
					geometry.vertexPositions[vertexOffset + i] = geometry.vertexPositions[vertexOffset + i];
					if (flipY)
					{
						geometry.vertexPositions[vertexOffset + i].y *= -1.0f;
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
					cgltf_accessor_read_float(attribute.data, i, &geometry.vertexNormals[vertexOffset + i].x, numComponents);
					//if (flipY)
					//{
					//	geometry.vertices[vertexOffset + i].normal.y *= -1.0f;
					//}
				}
			}
			else if (attribute.type == cgltf_attribute_type_texcoord)
			{
				const cgltf_size numComponents = cgltf_num_components(attribute.data->type);
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &geometry.vertexTexCoords[vertexOffset + i].x, numComponents);
				}
			}
			else if (attribute.type == cgltf_attribute_type_weights)
			{
				const cgltf_size numComponents = cgltf_num_components(attribute.data->type);
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &geometry.vertexSkinningWeights[vertexOffset + i].x, numComponents);
				}
			}
			else if (attribute.type == cgltf_attribute_type_joints)
			{
				const cgltf_size numComponents = cgltf_num_components(attribute.data->type);
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &geometry.vertexSkinningJointIndices[vertexOffset + i].x, numComponents);
				}
			}
		}

		/* Material should already be loaded before calling processMeshNode() */
		if (cgltfPrimitive.material)
		{
			primitiveNode.materialId = s_cgltfMaterialToMaterialId.at(cgltfPrimitive.material);
		}
		else
		{
			LOG_INFO("No material");
		}

		meshNode.primitives[primitiveIdx] = primitiveNode;
	}
}

static void traverseGltfNodes(Scene& scene, const cgltf_node& cgltfNode, int depth)
{
	Node* pParentNode = getNode(scene, cgltfNode);

	processGltfNode(scene, cgltfNode, pParentNode, depth);

	for (size_t i = 0; i < cgltfNode.children_count; i++)
	{
		traverseGltfNodes(scene, *cgltfNode.children[i], depth + 1);
	}
}

static void destroyStaticResources()
{
	s_cgltfTextureToTextureInfo.clear();
	s_cgltfMaterialToMaterial.clear();
	s_cgltfMaterialToMaterialId.clear();
	s_cgltfNodeToNodeIndex.clear();
	s_GeometryData.clear();
	s_Images.clear();
}
