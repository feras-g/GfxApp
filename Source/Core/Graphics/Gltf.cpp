#include "Gltf.hpp"

#define CGLTF_IMPLEMENTATION
#include <ThirdParty/cgltf/cgltf.h>

#include <string>
#include <unordered_set>
#include <future>
#include <fstream>

#include <Core/Config.hpp>
#include <Core/Util/Assert.hpp>
#include <Core/Util/Logger.h>
#include <Core/Util/Timer.h>
#include <Core/Image.h>
#include <Core/Graphics/Components/RenderBackend.h>
#include <Core/Graphics/Renderers/DebugLineRenderer.hpp>
#include <Core/Graphics/Mesh.h>


#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>

/* Temporary mesh geometry data filled during node traversal, used at mesh creation time, deleted after. */
struct MeshGeometryData
{
	std::vector<uint32_t> indices;
	std::vector<TriangleIndices> triangles;

	std::vector<glm::vec3> positions;
	std::vector<glm::vec3> normals;
	std::vector<glm::vec2> texcoord_0;
	std::vector<glm::vec2> texcoord_1;
	std::vector<glm::vec4> skinWeights;
	std::vector<glm::vec4> skinJointIndices;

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
		INVALID,
	} textureType = Type::INVALID;
	
	Sampler sampler;

	constexpr Format GetFormat() const
	{
		switch (textureType)
		{
		case Type::BASE_COLOR:
			return Format::R8G8B8A8_UNORM;
		case Type::NORMAL:
			return Format::R8G8B8A8_UNORM;
		case Type::EMISSIVE:
			return Format::R8G8B8A8_UNORM;
		case Type::METALLIC_ROUGHNESS:
			return Format::R8G8_UNORM;
		case Type::SPECULAR:
			return Format::R8_UNORM;
		default:
			return Format::NONE;
		}
	}
};



Sampler getSampler(RenderBackend& renderBackend, cgltf_sampler* pSampler)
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

	renderBackend.getOrCreateSampler(sampler);

	return sampler;
}



static std::unordered_map<cgltf_texture*, TextureInfo> s_cgltfTextureToTextureInfo;
static std::unordered_map<cgltf_material*, Material> s_cgltfMaterialToMaterial; // Maps a cgltf_material pointer to the create Material object (useful to avoid create multiple time the same material)
static std::unordered_map<cgltf_material*, size_t> s_cgltfMaterialToMaterialId;
static std::unordered_map<cgltf_node const *, size_t> s_cgltfNodeToNodeIndex; /* Node index into the scene's node array */
static std::vector<Image> s_Images;
static std::vector<MeshGeometryData> s_MeshGeometryData;

static void loadGltfTexturesImages(std::string textureDirectory, cgltf_texture* gltfTextures, uint32_t textureCount);
static void processGltfNode(GLTFScene& scene, const cgltf_node& cgltfNode, Node* pNode, int depth);
static void processGltfMeshNode(GLTFScene& scene, GltfMesh& meshNode, MeshGeometryData& geometry, const cgltf_mesh& gltfMeshNode);
static void traverseGltfNodes(GLTFScene& model, const cgltf_node& cgltfNode, int parentNodeIndex);
static void loadAnimations(GLTFScene& scene, cgltf_animation* animation, uint32_t animationsCount);
static void destroyStaticResources();

bool GLTFScene::createFromFile(RenderBackend& renderBackend, const char* filename, SceneLoadOption loadOptions)
{
	static const std::string modelBaseFolder(EngineConfig::getAssetsBasePath() + "/Models/");

	if ((loadOptions & SceneLoadOption::LOAD_OPTION_FLIP_Y_COORD) == SceneLoadOption::LOAD_OPTION_FLIP_Y_COORD)
	{
		m_FlipY = true;
	}

	/* Absolute path containing the model name */
	std::string fullAbsolutePath = modelBaseFolder + filename;

	std::ifstream f(fullAbsolutePath.c_str());
	if (not f.good())
	{
		LOG_ERROR("Error GLTFScene::createFromFile : %s", strerror(errno));
		return false;
	}
	
	{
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
			return false;
		}

		createDescriptorSet(renderBackend);
		createSceneMeshes(renderBackend);
		printSceneStats();
		destroyStaticResources();
	}

	return true;
}

void GLTFScene::createTextures(RenderBackend& renderBackend, cgltf_texture* gltfTextures, uint32_t textureCount)
{
	/* Create textures */
	textures.resize(textureCount);

	/* Default texture */
	//textures[0].debugName = "Fallback Texture";
	//textures[0].desc.width = (uint32_t)s_Images[0].imageInfo.width;
	//textures[0].desc.height = (uint32_t)s_Images[0].imageInfo.height;
	//textures[0].desc.format = Format::R8G8B8A8_UNORM;
	//textures[0].desc.imageLayout = ImageLayout::UNDEFINED;
	//textures[0].desc.imageAspect = ImageAspect::ASPECT_COLOR;
	//textures[0].desc.imageType = ImageType::TEXTURE_2D;
	//textures[0].desc.imageUsage = ImageUsage::USAGE_SAMPLED;
	//textures[0].sampler = renderBackend.GetSampler(SamplerType::CLAMP_LINEAR);
	//renderBackend.createTexture(textures[0], s_Images[0].getDataPtr(), s_Images[0].getSizeBytes(), true);

	/* Create the API texture objects */
	for (size_t i = 0; i < textureCount; i++)
	{
		const TextureInfo& textureInfo = s_cgltfTextureToTextureInfo.at(&gltfTextures[i]);
		textures[i].debugName = textureInfo.name.c_str();
		textures[i].desc =
		{
			.width = (uint32_t)s_Images[i].imageInfo.width,
			.height = (uint32_t)s_Images[i].imageInfo.height,
			.format = textureInfo.GetFormat(),
			.imageLayout = ImageLayout::UNDEFINED,
			.imageAspect = ImageAspect::ASPECT_COLOR,
			.imageType = ImageType::TEXTURE_2D,
			.imageUsage = ImageUsage::USAGE_SAMPLED
		};

		if (!textureInfo.sampler.gfxApiResourceHandle.isValid())
		{
			textures[i].sampler = getSampler(renderBackend, nullptr);
		}
		else
		{
			textures[i].sampler = textureInfo.sampler;
		}


		renderBackend.createTexture(textures[i], s_Images[i].getDataPtr(), s_Images[i].getSizeBytes(), true);
	}

	s_Images.clear();
}

void GLTFScene::createSceneMeshes(RenderBackend& renderBackend)
{
	static int meshCount = 0;
	for (size_t geometryIdx = 0; geometryIdx < s_MeshGeometryData.size(); geometryIdx++)
	{
		MeshGeometryData& geometryData = s_MeshGeometryData[geometryIdx];
		Mesh& mesh = meshes[geometryIdx];

		std::string name = "GLTF Mesh %" + std::to_string(meshCount++);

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


			mesh.createFromData<SkinnedMeshVertex::Element>(renderBackend, name.c_str(), skinnedMeshVertices, geometryData.indices, geometryData.triangles);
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

			mesh.createFromData<StaticMeshVertex::Element>(renderBackend, name.c_str(), staticMeshVertices, geometryData.indices, geometryData.triangles);
		}
	}

	s_MeshGeometryData.clear();
}

void GLTFScene::createDescriptorSetLayouts(RenderBackend& renderBackend)
{
	static uint32_t defaultTextureDescriptorArraySize = 2048;
	DescriptorBinding m_MaterialsBufferBinding = { "Materials", MATERIALS_BUFFER_BINDING_INDEX, 1,  DescriptorType::STORAGE_BUFFER, ShaderStage::SHADER_STAGE_FRAGMENT };
	DescriptorBinding m_BindlessTexturesBinding = { "Bindless Textures", TEXTURES_BUFFER_BINDING_INDEX, defaultTextureDescriptorArraySize, DescriptorType::COMBINED_IMAGE_SAMPLER, ShaderStage::SHADER_STAGE_FRAGMENT };
	DescriptorBinding m_JointsBufferBinding = { "Joints", JOINTS_BUFFER_BINDING_INDEX, 1, DescriptorType::STORAGE_BUFFER, ShaderStage::SHADER_STAGE_VERTEX };

	if (not s_StaticMeshDescriptorSetLayout.gfxApiResourceHandle.isValid())
	{
		s_StaticMeshDescriptorSetLayout.debugName = "Static Mesh Descriptor Set Layout";
		s_StaticMeshDescriptorSetLayout.bindings = { m_MaterialsBufferBinding, m_BindlessTexturesBinding };
		renderBackend.createDescriptorSetLayout(s_StaticMeshDescriptorSetLayout);
	}

	if (not s_SkinnedMeshDescriptorSetLayout.gfxApiResourceHandle.isValid())
	{
		s_SkinnedMeshDescriptorSetLayout.debugName = "Skinned Mesh Descriptor Set Layout";
		s_SkinnedMeshDescriptorSetLayout.bindings = { m_MaterialsBufferBinding, m_BindlessTexturesBinding, m_JointsBufferBinding };
		renderBackend.createDescriptorSetLayout(s_SkinnedMeshDescriptorSetLayout);
	}
}

void GLTFScene::createDescriptorSet(RenderBackend& renderBackend)
{
	/* Create scene materials buffer */
	size_t materialCount = materials.empty() ? 1 : materials.size();
	m_MaterialsGPUBuffer.debugName = "Scene Materials";
	m_MaterialsGPUBuffer.desc.usageFlags = BufferDesc::Usage::STORAGE_BUFFER;
	m_MaterialsGPUBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_DEVICE_LOCAL;
	m_MaterialsGPUBuffer.desc.sizeBytes = sizeof(Material) * materialCount;

	static Material defaultMaterial;

	if (materials.empty())
	{
		renderBackend.createBuffer(m_MaterialsGPUBuffer, &defaultMaterial, sizeof(Material));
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

	std::vector<ImageDescriptor> textureDescriptorsArray(textures.size());
	for (size_t i = 0; i < textures.size(); i++)
	{
		textureDescriptorsArray[i].imageHandle = textures[i].gfxApiResourceHandle;
		textureDescriptorsArray[i].imageLayout = ImageLayout::SHADER_READ_ONLY;
		textureDescriptorsArray[i].sampler = textures[i].sampler;
	}

	BufferDescriptor materialsBufferDescriptor = { m_MaterialsGPUBuffer.gfxApiResourceHandle, 0, m_MaterialsGPUBuffer.desc.sizeBytes };

	{
		createDescriptorSetLayouts(renderBackend);

		/* Static Mesh Descriptor Set */
		{
			m_StaticSceneDescriptorSet.debugName = "GLTF Static Scene";
			m_StaticSceneDescriptorSet.assignLayout(s_StaticMeshDescriptorSetLayout);
			renderBackend.createDescriptorSet(m_StaticSceneDescriptorSet);
			m_StaticSceneDescriptorSet.writeDescriptorBindingData(0, { materialsBufferDescriptor });
			m_StaticSceneDescriptorSet.writeDescriptorBindingData(1, textureDescriptorsArray);
			renderBackend.updateDescriptorSet(m_StaticSceneDescriptorSet);
		}

		/* Skinned Mesh Descriptor Set */
		{
			if (joints.size() > 0)
			{
				m_MeshSkeletonGPUBuffer.debugName = "Mesh Skeletal Info";
				m_MeshSkeletonGPUBuffer.desc.usageFlags = BufferDesc::Usage::STORAGE_BUFFER;
				m_MeshSkeletonGPUBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
				m_MeshSkeletonGPUBuffer.desc.sizeBytes = sizeof(Joint) * joints.size();
				renderBackend.createBuffer(m_MeshSkeletonGPUBuffer, joints.data(), sizeof(Joint) * joints.size());
				renderBackend.mapBuffer(m_MeshSkeletonGPUBuffer, 0, sizeof(Joint) * joints.size());

				BufferDescriptor jointsBufferDescriptor = { m_MeshSkeletonGPUBuffer.gfxApiResourceHandle, 0, m_MeshSkeletonGPUBuffer.desc.sizeBytes };

				m_SceneWithSkinningDescriptorSet.debugName = "GLTF Scene with Skinning";
				m_SceneWithSkinningDescriptorSet.assignLayout(s_SkinnedMeshDescriptorSetLayout);
				renderBackend.createDescriptorSet(m_SceneWithSkinningDescriptorSet);
				m_SceneWithSkinningDescriptorSet.writeDescriptorBindingData(0, { materialsBufferDescriptor });
				m_SceneWithSkinningDescriptorSet.writeDescriptorBindingData(1, textureDescriptorsArray);
				m_SceneWithSkinningDescriptorSet.writeDescriptorBindingData(2, { jointsBufferDescriptor });
				renderBackend.updateDescriptorSet(m_SceneWithSkinningDescriptorSet);
			}


		}
	}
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

void GLTFScene::printSceneStats()
{
	LOG_DEBUG("=== SCENE STATS ===");
	LOG_DEBUG("{} aabb(s)", aabbs.size());
	LOG_DEBUG("{} rootNodes(s)", rootNodeIndices.size());
	LOG_DEBUG("{} node(s)", nodes.size());
	LOG_DEBUG("{} mesh node(s)", meshNodes.size());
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

void GLTFScene::update()
{
	int currentAnimationIndex = 0;
	updateAnimation(currentAnimationIndex, Timer::getTime());
}

void GLTFScene::drawStaticMeshes(RenderBackend& renderBackend, const DescriptorSet& frameDescriptorSet, const GraphicsPipeline& pipeline, CommandBuffer cmdBuffer)
{
	if (staticMeshList.empty())
	{
		return;
	}

	renderBackend.bindPipeline(cmdBuffer, pipeline);
	renderBackend.bindDescriptorSet(cmdBuffer, FRAME_DESCRIPTOR_SET_INDEX, pipeline, frameDescriptorSet);
	renderBackend.bindDescriptorSet(cmdBuffer, SCENE_DESCRIPTOR_SET_INDEX, pipeline, m_StaticSceneDescriptorSet);

	for (int staticMeshIdx : staticMeshList)
	{
		Mesh& mesh = meshes[meshNodes[staticMeshIdx].meshIndex];

		renderBackend.bindDescriptorSet(cmdBuffer, MESH_DESCRIPTOR_SET_INDEX, pipeline, mesh.getDescriptorSet());
		renderBackend.bindVertexBuffer(cmdBuffer, mesh.getVertexBuffer());
		renderBackend.bindIndexBuffer(cmdBuffer, mesh.getIndexBuffer());

		for (const GltfMeshPrimitive& primitive : meshNodes[staticMeshIdx].primitives)
		{
			MeshPushConstant primitivePushConstant;
			primitivePushConstant.materialId = primitive.materialId;
			primitivePushConstant.debugColor = primitive.debugColor;
			primitivePushConstant.worldMatrix = meshNodes[staticMeshIdx].worldMatrix;
			renderBackend.pushConstants(cmdBuffer, pipeline, (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT), 0, sizeof(MeshPushConstant), &primitivePushConstant);
			renderBackend.drawIndexed(primitive.indexCount, mesh.getInstanceCount(), primitive.firstIndex, 0);
		}
	}
}

void GLTFScene::drawSkinnedMeshes(RenderBackend& renderBackend, const DescriptorSet& frameDescriptorSet, const GraphicsPipeline& pipeline, CommandBuffer cmdBuffer)
{
	if (skinnedMeshList.empty())
	{
		return;
	}

	renderBackend.bindPipeline(cmdBuffer, pipeline);
	renderBackend.bindDescriptorSet(cmdBuffer, FRAME_DESCRIPTOR_SET_INDEX, pipeline, frameDescriptorSet);
	renderBackend.bindDescriptorSet(cmdBuffer, SCENE_DESCRIPTOR_SET_INDEX, pipeline, m_SceneWithSkinningDescriptorSet);

	for (int skinnedMeshIdx : skinnedMeshList)
	{
		Mesh& mesh = meshes[meshNodes[skinnedMeshIdx].meshIndex];

		renderBackend.bindDescriptorSet(cmdBuffer, MESH_DESCRIPTOR_SET_INDEX, pipeline, mesh.getDescriptorSet());
		renderBackend.bindVertexBuffer(cmdBuffer, mesh.getVertexBuffer());
		renderBackend.bindIndexBuffer(cmdBuffer, mesh.getIndexBuffer());

		for (const GltfMeshPrimitive& primitive : meshNodes[skinnedMeshIdx].primitives)
		{
			MeshPushConstant primitivePushConstant;
			primitivePushConstant.materialId = primitive.materialId;
			primitivePushConstant.debugColor = primitive.debugColor;
			primitivePushConstant.worldMatrix = meshNodes[skinnedMeshIdx].worldMatrix;
			renderBackend.pushConstants(cmdBuffer, pipeline, (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT), 0, sizeof(MeshPushConstant), &primitivePushConstant);
			renderBackend.drawIndexed(primitive.indexCount, mesh.getInstanceCount(), primitive.firstIndex, 0);
		}
	}
}

glm::mat4 GLTFScene::getNodeGlobalMatrix(const Node& node)
{
	glm::mat4 mat = node.getLocalMatrix();

	int parentIdx = node.parentNodeIndex;
	if (parentIdx != -1)
	{
		mat = getNodeGlobalMatrix(nodes[parentIdx]) * mat;
	}

	return mat;
}

void GLTFScene::updateAnimation(size_t animationIndex, float time)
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
		for (int nodeIndex : skins[0].jointNodeIndices)
		{
			/*	To get the global transform of the current joint,
			 *  we first need to get the global transform of the parent,
			 *  then multiply it with the local transform of the current joint
			 */

			Node& jointNode = nodes[nodeIndex];
			Joint& jointObject = joints[jointNode.jointObjectIndex];

			jointObject.jointMatrix = getNodeGlobalMatrix(jointNode) * jointNode.inverseBindMatrix;
		}
	}

	/* Update joints GPU buffer */
	memcpy(m_MeshSkeletonGPUBuffer.mapPtr, joints.data(), sizeof(Joint) * joints.size());
}

void GLTFScene::createMaterials(RenderBackend& renderBackend, cgltf_material* cgltfMaterials, size_t cgltfMaterialsCount)
{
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
			if (gltfMaterial->pbr_metallic_roughness.base_color_texture.texture)
			{
				cgltf_texture* pCgltfTexture = gltfMaterial->pbr_metallic_roughness.base_color_texture.texture;

				TextureInfo& textureInfo = s_cgltfTextureToTextureInfo.at(gltfMaterial->pbr_metallic_roughness.base_color_texture.texture);
				textureInfo.textureType = TextureInfo::Type::BASE_COLOR;
				textureInfo.sampler = getSampler(renderBackend, pCgltfTexture->sampler);

				material.baseColorTexId = textureInfo.id;
				material.baseColorFactor[0] = gltfMaterial->pbr_metallic_roughness.base_color_factor[0];
				material.baseColorFactor[1] = gltfMaterial->pbr_metallic_roughness.base_color_factor[1];
				material.baseColorFactor[2] = gltfMaterial->pbr_metallic_roughness.base_color_factor[2];
				material.baseColorFactor[3] = gltfMaterial->pbr_metallic_roughness.base_color_factor[3];
			}

			if (gltfMaterial->pbr_metallic_roughness.metallic_roughness_texture.texture)
			{
				cgltf_texture* pCgltfTexture = gltfMaterial->pbr_metallic_roughness.metallic_roughness_texture.texture;
				TextureInfo& textureInfo = s_cgltfTextureToTextureInfo.at(gltfMaterial->pbr_metallic_roughness.metallic_roughness_texture.texture);

				LOG_INFO("Name : {}", textureInfo.name);

				textureInfo.textureType = TextureInfo::Type::METALLIC_ROUGHNESS;
				textureInfo.sampler = getSampler(renderBackend, pCgltfTexture->sampler);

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

		if (gltfMaterial->has_specular && gltfMaterial->specular.specular_texture.texture)
		{
			cgltf_texture* pCgltfTexture = gltfMaterial->specular.specular_texture.texture;
			TextureInfo& textureInfo = s_cgltfTextureToTextureInfo.at(gltfMaterial->specular.specular_texture.texture);
			textureInfo.textureType = TextureInfo::Type::SPECULAR;
			textureInfo.sampler = getSampler(renderBackend, pCgltfTexture->sampler);
		}
		
		if (gltfMaterial->emissive_texture.texture)
		{
			cgltf_texture* pCgltfTexture = gltfMaterial->emissive_texture.texture;
			TextureInfo& textureInfo = s_cgltfTextureToTextureInfo.at(gltfMaterial->emissive_texture.texture);
			textureInfo.textureType = TextureInfo::Type::EMISSIVE;
			textureInfo.sampler = getSampler(renderBackend, pCgltfTexture->sampler);
			material.emissiveTexId = textureInfo.id;
		}

		if (gltfMaterial->normal_texture.texture)
		{
			cgltf_texture* pCgltfTexture = gltfMaterial->normal_texture.texture;
			TextureInfo& textureInfo = s_cgltfTextureToTextureInfo.at(gltfMaterial->normal_texture.texture);
			textureInfo.textureType = TextureInfo::Type::NORMAL;
			textureInfo.sampler = getSampler(renderBackend, pCgltfTexture->sampler);
			material.normalTexId = textureInfo.id;
		}

		material.emissiveFactor[0] = gltfMaterial->emissive_factor[0];
		material.emissiveFactor[1] = gltfMaterial->emissive_factor[1];
		material.emissiveFactor[2] = gltfMaterial->emissive_factor[2];
		//material.emissiveColor[3] = static_cast<float>(gltfMaterial->emissive_strength.emissive_strength);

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
	s_Images.resize(textureCount);

	double start = Timer::getTime();

	/* Default image */
	//s_Images[0].loadFromFile(EngineConfig::get().assetsBasePath + "/Images/" + "default.png");

	std::vector<std::future<void>> futuresLoadImages;

	for (uint32_t i = 0; i < textureCount; i++)
	{
		s_cgltfTextureToTextureInfo[&gltfTextures[i]].id = i;
		s_cgltfTextureToTextureInfo[&gltfTextures[i]].name = gltfTextures[i].image->name ? gltfTextures[i].image->name : "Unnamed Texture " + std::to_string(i);

		std::future<void> f;

		if (gltfTextures[i].image->uri)
		{
			f = std::async(std::launch::async, &Image::loadFromFile, std::ref(s_Images[i]), textureDirectory + gltfTextures[i].image->uri);
		}
		else if (gltfTextures[i].image->buffer_view && gltfTextures[i].image->buffer_view->buffer->data)
		{
			size_t offsetBytes = gltfTextures[i].image->buffer_view->offset;
			size_t sizeBytes = gltfTextures[i].image->buffer_view->size;
			unsigned char* imageData = static_cast<unsigned char*>(gltfTextures[i].image->buffer_view->buffer->data);
			f = std::async(std::launch::async, &Image::loadFromMemory, std::ref(s_Images[i]), imageData + offsetBytes, sizeBytes);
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
static void loadAnimations(GLTFScene& scene, cgltf_animation* cgltfAnimation, uint32_t animationsCount)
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
	/* Local matrix */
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

	
	/* Global matrix */
	cgltf_node_transform_world(&cgltfNode, glm::value_ptr(node.globalMatrix));
	
}

/*
	Returns a pointer to the Node object corresponding to the passed cgltf_node.
*/
static Node* getNode(GLTFScene& scene, const cgltf_node& cgltfNode)
{
	return &scene.nodes.at(s_cgltfNodeToNodeIndex.at(&cgltfNode));
}

/* Responsible of Dispatching the node type specialized processing function */
static void processGltfNode(GLTFScene& scene, const cgltf_node& cgltfNode, Node* pNode, int depth)
{
	pNode->name = cgltfNode.name ? cgltfNode.name : "Node_" + std::to_string(pNode->nodeIndex);
	setNodeTransform(cgltfNode, *pNode);

	if (cgltfNode.parent)
	{
		pNode->parentNodeIndex = s_cgltfNodeToNodeIndex.at(cgltfNode.parent);
		scene.nodes[s_cgltfNodeToNodeIndex.at(cgltfNode.parent)].childNodesIndices.push_back(pNode->nodeIndex);
	}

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
			pNode->meshIndex = scene.meshNodes.size();
			pMeshNode = &scene.meshNodes.emplace_back();
			pMeshNode->isASkinnedMesh = (nullptr != cgltfNode.skin);
			pMeshNode->meshIndex = scene.meshes.size();
			scene.meshes.emplace_back();
			cgltf_node_transform_world(&cgltfNode, glm::value_ptr(pMeshNode->worldMatrix));

			if (not pMeshNode->isASkinnedMesh)
			{
				scene.staticMeshList.push_back(pNode->meshIndex);
			}
		}
		else
		{
			pMeshNode = &scene.meshNodes[pNode->meshIndex];
		}

		processGltfMeshNode(scene, *pMeshNode, s_MeshGeometryData.emplace_back(), *cgltfNode.mesh);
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
				skin.jointNodeIndices.push_back(pJointNode->nodeIndex);
				pJointNode->name = cgltfJointNode->name ? cgltfJointNode->name : "JointNode_" + std::to_string(jointIdx);

				/*	To get the global transform of the current joint,
				 *  we first need to get the global transform of the parent,
				 *  then multiply it with the local transform of the current joint
				 */

				glm::mat4 globalNodeTransform;
				cgltf_node_transform_world(cgltfJointNode, glm::value_ptr(globalNodeTransform));
				assert(globalNodeTransform == pJointNode->globalMatrix);
				cgltf_accessor_read_float(cgltfNode.skin->inverse_bind_matrices, jointIdx, glm::value_ptr(pJointNode->inverseBindMatrix), 16);

				pJointNode->jointObjectIndex = scene.joints.size();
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

static void processGltfMeshNode(GLTFScene& scene, GltfMesh& meshNode, MeshGeometryData& geometry, const cgltf_mesh& gltfMeshNode)
{
	const bool flipY = scene.loadFlipY();

	meshNode.primitives.resize(gltfMeshNode.primitives_count);
	for (size_t primitiveIdx = 0; primitiveIdx < gltfMeshNode.primitives_count; primitiveIdx++)
	{
		const cgltf_primitive& cgltfPrimitive = gltfMeshNode.primitives[primitiveIdx];
		const size_t vertexOffset = geometry.positions.size();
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
		geometry.positions.resize(geometry.positions.size() + primitiveNode.vertexCount);
		geometry.normals.resize(geometry.normals.size() + primitiveNode.vertexCount);
		geometry.texcoord_0.resize(geometry.texcoord_0.size() + primitiveNode.vertexCount);
		//geometry.texcoord_1.resize(geometry.texcoord_1.size() + primitiveNode.vertexCount);

		if (meshNode.isASkinnedMesh)
		{
			geometry.skinJointIndices.resize(geometry.skinJointIndices.size() + primitiveNode.vertexCount);
			geometry.skinWeights.resize(geometry.skinWeights.size() + primitiveNode.vertexCount);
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
					cgltf_accessor_read_float(attribute.data, i, &geometry.positions[vertexOffset + i].x, numComponents);
					geometry.positions[vertexOffset + i] = geometry.positions[vertexOffset + i];
					if (flipY)
					{
						geometry.positions[vertexOffset + i].y *= -1.0f;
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
					cgltf_accessor_read_float(attribute.data, i, &geometry.normals[vertexOffset + i].x, numComponents);
					//if (flipY)
					//{
					//	geometry.vertices[vertexOffset + i].normal.y *= -1.0f;
					//}
				}
			}
			else if (attribute.type == cgltf_attribute_type_texcoord)
			{
				const cgltf_size numComponents = cgltf_num_components(attribute.data->type);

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
				const cgltf_size numComponents = cgltf_num_components(attribute.data->type);
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &geometry.skinWeights[vertexOffset + i].x, numComponents);
				}
			}
			else if (attribute.type == cgltf_attribute_type_joints)
			{
				const cgltf_size numComponents = cgltf_num_components(attribute.data->type);
				for (size_t i = 0; i < attribute.data->count; i++)
				{
					cgltf_accessor_read_float(attribute.data, i, &geometry.skinJointIndices[vertexOffset + i].x, numComponents);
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

static void traverseGltfNodes(GLTFScene& scene, const cgltf_node& cgltfNode, int depth)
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
	s_MeshGeometryData.clear();
	s_Images.clear();
}
