#include "Model.hpp"


#include <Core/Graphics/ShaderDefinitions/Material.h>
#include <Core/Graphics/LightingManager.hpp>
#include <Core/Image.h>
#include <Core/EngineConfig.hpp>

#include <Core/Graphics/RenderBackends/RenderBackend.h>
#include <Core/Graphics/Gltf.hpp>
#include <Core/Graphics/Scene.hpp>

bool Model::LoadFromFile(RenderBackend& renderBackend, Scene& scene, std::string filename)
{
	std::string ext = filename.substr(filename.find_last_of('.') + 1);
	std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

	m_MaterialsGPUBuffer = std::make_unique<Buffer>();

	m_RootNode = std::make_shared<SceneNode>(filename.c_str());
	if (ext == "gltf" || ext == "glb")
	{
		return GLTFImporter::LoadModelFromFile(renderBackend, scene, *this, filename.c_str());
	}

	CreateDescriptorSet(renderBackend);

	return false;
}

void Model::CreateDescriptorSet(RenderBackend& renderBackend)
{
	static const uint32_t MATERIALS_BUFFER_BINDING_INDEX = 0;
	static const uint32_t BINDLESS_TEXTURES_BINDING_INDEX = 1;
	static const uint32_t defaultTextureDescriptorArraySize = 512;

	m_DescriptorSetLayout = std::make_unique<DescriptorSetLayout>();
	m_DescriptorSet = std::make_unique<DescriptorSet>();

	if (not m_DescriptorSetLayout->IsValid())
	{
		DescriptorBinding materialsBufferBinding  = { "Materials", MATERIALS_BUFFER_BINDING_INDEX, 1,  DescriptorType::STORAGE_BUFFER, ShaderStage::SHADER_STAGE_FRAGMENT };
		DescriptorBinding bindlessTexturesBinding = { "Bindless Textures", BINDLESS_TEXTURES_BINDING_INDEX, defaultTextureDescriptorArraySize, DescriptorType::COMBINED_IMAGE_SAMPLER, ShaderStage::SHADER_STAGE_FRAGMENT };

		m_DescriptorSetLayout->debugName = "Mesh Descriptor Set Layout";
		m_DescriptorSetLayout->bindings = { materialsBufferBinding, bindlessTexturesBinding };
		renderBackend.CreateDescriptorSetLayout(*m_DescriptorSetLayout);
	}

	/* Create descriptor set layout once */
	m_DescriptorSet->AssignLayout(*m_DescriptorSetLayout);

	static Material m_DefaultMaterial;
	static Buffer m_DefaultMaterialGPUBuffer;
	static Texture m_DefaultTexture;
	static ImageDescriptor defaultTextureDescriptor;

	static bool m_hasCreatedDefaultResources = false;

	if (not m_hasCreatedDefaultResources)
	{
		/* Materials */
		constexpr size_t defaultMaterialCount = 1;
		m_DefaultMaterialGPUBuffer.debugName = "Mesh Materials";
		m_DefaultMaterialGPUBuffer.desc.usageFlags = BufferUsage::BU_STORAGE_BUFFER;
		m_DefaultMaterialGPUBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_DEVICE_LOCAL;
		m_DefaultMaterialGPUBuffer.desc.sizeBytes = sizeof(Material) * defaultMaterialCount;
		renderBackend.CreateBuffer(m_DefaultMaterialGPUBuffer, &m_DefaultMaterial, sizeof(Material) * defaultMaterialCount);

		/* Textures */
		Image defaultImage;
		defaultImage.LoadFromFile(EngineConfig::getAssetsBasePath() + "/Images/" + "default.png");
		m_DefaultTexture.debugName = "Default Texture";
		m_DefaultTexture.desc.width = (uint32_t)defaultImage.imageInfo.width;
		m_DefaultTexture.desc.height = (uint32_t)defaultImage.imageInfo.height;
		m_DefaultTexture.desc.format = Format::R8G8B8A8_UNORM;
		m_DefaultTexture.desc.imageLayout = ImageLayout::UNDEFINED;
		m_DefaultTexture.desc.imageAspect = ImageAspect::ASPECT_COLOR;
		m_DefaultTexture.desc.imageType = ImageType::TEXTURE_2D;
		m_DefaultTexture.desc.imageUsage = ImageUsage::USAGE_SAMPLED;
		m_DefaultTexture.sampler = renderBackend.GetOrCreateSampler(SamplerType::CLAMP_LINEAR);
		renderBackend.CreateTexture(m_DefaultTexture, defaultImage.GetDataPtr(), defaultImage.GetSizeBytes(), true);

		defaultTextureDescriptor =
		{
			.imageHandle = m_DefaultTexture.GetGfxApiResourceHandle(),
			.imageLayout = ImageLayout::SHADER_READ_ONLY,
			.sampler = m_DefaultTexture.sampler,
		};
	}

	/* Update descriptor set */
	m_DescriptorSet->WriteDescriptorBindingData(MATERIALS_BUFFER_BINDING_INDEX, { { m_DefaultMaterialGPUBuffer.GetGfxApiResourceHandle(), 0, m_DefaultMaterialGPUBuffer.desc.sizeBytes } });
	m_DescriptorSet->WriteDescriptorBindingData(BINDLESS_TEXTURES_BINDING_INDEX, { defaultTextureDescriptor });
}


DescriptorSetLayout& Model::GetOrCreateSkinnedMeshDescriptorSetLayout(RenderBackend& renderBackend)
{
	static DescriptorSetLayout s_SkinnedMeshDescriptorSetLayout;

	if (not s_SkinnedMeshDescriptorSetLayout.IsValid())
	{
		DescriptorBinding jointsBufferBinding = { "Joints", 0, 1, DescriptorType::STORAGE_BUFFER, ShaderStage::SHADER_STAGE_VERTEX };
		s_SkinnedMeshDescriptorSetLayout.debugName = "Skinned Mesh Descriptor Set Layout";
		s_SkinnedMeshDescriptorSetLayout.bindings = { jointsBufferBinding };
		renderBackend.CreateDescriptorSetLayout(s_SkinnedMeshDescriptorSetLayout);
	}

	return s_SkinnedMeshDescriptorSetLayout;
}

void Model::CreateSkinnedMeshDescriptorSet(RenderBackend& renderBackend)
{
	std::vector<Joint> joints = m_Joints;

	m_MeshSkeletonGPUBuffer = std::make_unique<Buffer>();
	m_JointsDescriptorSet = std::make_unique<DescriptorSet>();

	/* Skinned Mesh Descriptor Set */
	if (joints.size() > 0)
	{
		m_MeshSkeletonGPUBuffer->debugName = "Mesh Skeletal Info";
		m_MeshSkeletonGPUBuffer->desc.usageFlags = BufferUsage::BU_STORAGE_BUFFER;
		m_MeshSkeletonGPUBuffer->desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
		m_MeshSkeletonGPUBuffer->desc.sizeBytes = (uint32_t)(sizeof(Joint) * joints.size());
		renderBackend.CreateBuffer(*m_MeshSkeletonGPUBuffer, joints.data(), sizeof(Joint) * joints.size());
		renderBackend.mapBuffer(*m_MeshSkeletonGPUBuffer, 0, sizeof(Joint) * joints.size());

		BufferDescriptor jointsBufferDescriptor = { m_MeshSkeletonGPUBuffer->GetGfxApiResourceHandle(), 0, m_MeshSkeletonGPUBuffer->desc.sizeBytes };

		GetOrCreateSkinnedMeshDescriptorSetLayout(renderBackend);

		m_JointsDescriptorSet->debugName = "Model with Skinning";
		m_JointsDescriptorSet->AssignLayout(GetOrCreateSkinnedMeshDescriptorSetLayout(renderBackend));
		renderBackend.CreateDescriptorSet(*m_JointsDescriptorSet);
		m_JointsDescriptorSet->WriteDescriptorBindingData(0, { jointsBufferDescriptor });
		renderBackend.UpdateDescriptorSet(*m_JointsDescriptorSet);
	}
}

//void GLTFImporter::update()
//{
//	//int currentAnimationIndex = 0;
//	//updateAnimation(currentAnimationIndex, Timer::getTime());
//}

//void GLTFImporter::updateAnimation(size_t animationIndex, float time)
//{
//	//if (animations.empty())
//	//{
//	//	return;
//	//}
//
//	//ENGINE_ASSERT(animationIndex < animations.size());
//
//	//const AnimationData& anim = animations[animationIndex];
//
//	///* Update joints CPU data */
//	//for (size_t channelIdx = 0; channelIdx < anim.channels.size(); channelIdx++)
//	//{
//	//	const AnimationChannel& animChannel = anim.channels[channelIdx];
//	//	for (size_t samplerIdx = 0; samplerIdx < anim.samplers.size(); samplerIdx++)
//	//	{
//	//		const AnimationSampler& animSampler = anim.samplers[animChannel.samplerIndex];
//
//	//		const glm::vec4 interpolatedValue = animSampler.sample(time, animChannel.pathType);
//	//		
//	//		if (animChannel.pathType == AnimationPathType::PATH_TRANSLATION)
//	//		{
//	//			animChannel.targetNode->SetTranslation(interpolatedValue);
//	//		}
//	//		else if (animChannel.pathType == AnimationPathType::PATH_ROTATION)
//	//		{
//	//			animChannel.targetNode->SetRotation(glm::make_quat(glm::value_ptr(interpolatedValue)));
//	//		}
//	//		else if (animChannel.pathType == AnimationPathType::PATH_SCALE)
//	//		{
//	//			animChannel.targetNode->SetScale(interpolatedValue);
//	//		}
//	//	}
//	//}
//
//	//if (not skins.empty())
//	//{
//	//	for (std::shared_ptr<SceneNode> jointSceneNode : skins[0].jointNodes)
//	//	{
//	//		/*	To get the global transform of the current joint,
//	//		 *  we first need to get the global transform of the parent,
//	//		 *  then multiply it with the local transform of the current joint
//	//		 */
//
//	//		Joint& joint = *jointSceneNode->m_Joint;
//	//		joint.matrix = jointSceneNode->GetWorldTransform() * jointSceneNode->GetInverseBindMatrix();
//	//	}
//	//}
//
//	///* Update joints GPU buffer */
//	//memcpy(m_MeshSkeletonGPUBuffer.mapPtr, joints.data(), sizeof(Joint) * joints.size());
//}


//static void printChildren(std::span<std::shared_ptr<SceneNode>> nodes, std::shared_ptr<SceneNode> node, int depth)
//{
//	std::string spaces;
//	for (int i = 0; i < depth; i++)
//	{
//		spaces += " ";
//	}
//
//	LOG_TRACE("{} {}", spaces.c_str(), node->GetName());
//	for (auto childNodeIte = node->ChildrenBegin(); childNodeIte != node->ChildrenEnd(); childNodeIte++)
//	{
//		printChildren(nodes, *childNodeIte, depth + 1);
//	}
//}

//void GLTFImporter::printSceneStats()
//{
//	LOG_DEBUG("=== SCENE STATS ===");
//	LOG_DEBUG("{} aabb(s)", aabbs.size());
//	LOG_DEBUG("{} node(s)", nodes.size());
//	LOG_DEBUG("{} visited node(s)", s_cgltfNodeToSceneNode.size());
//	LOG_DEBUG("{} material(s)", materials.size());
//	LOG_DEBUG("{} texture(s)", textures.size());
//	LOG_DEBUG("{} joint(s)", joints.size());
//	LOG_DEBUG("{} animation(s)", animations.size());
//
//	for (std::shared_ptr<SceneNode> node : rootNodes)
//	{
//		printChildren(nodes, node, 0);
//	}
//
//	LOG_DEBUG("=== SCENE STATS ===");
//}