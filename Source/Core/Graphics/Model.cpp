#include "Model.hpp"

#include <Core/Graphics/ShaderDefinitions/Material.h>
#include <Core/Graphics/LightingManager.hpp>
#include <Core/Image.h>
#include <Core/EngineConfig.hpp>

#include <Core/Graphics/RenderBackends/RenderBackend.h>
#include <Core/Graphics/Gltf.hpp>
#include <Core/Graphics/Scene.hpp>
#include <Core/Util/Timer.h>

#include <glm/gtc/type_ptr.hpp>

Model::Model(const char* name)
{
}

bool Model::LoadFromFile(RenderBackend& renderBackend, Scene& scene, std::string filename)
{
	std::string ext = filename.substr(filename.find_last_of('.') + 1);
	std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

	m_MaterialsGPUBuffer = std::make_unique<Buffer>();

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
	m_DescriptorSet->SetLayout(*m_DescriptorSetLayout);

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

//void GLTFImporter::update()
//{
//	//int currentAnimationIndex = 0;
//	//updateAnimation(currentAnimationIndex, Timer::getTime());
//}

void Model::Animate(size_t animationClipIndex, float time)
{
	if (animationClipIndex < 0 || animationClipIndex >= m_Animations.size())
	{
		return;
	}

	ENGINE_ASSERT(animationClipIndex < m_Animations.size());

	/* ANIMATION KEYFRAMES */
	m_Animations[animationClipIndex].Animate(time);
}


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