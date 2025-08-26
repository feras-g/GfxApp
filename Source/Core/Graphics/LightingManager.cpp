#include "LightingManager.hpp"

#include "Core/Util/Logger.h"
#include "Core/Graphics/Gltf.hpp"
#include "Core/Graphics/Mesh.h"
#include "Core/Util/Timer.h"

static Mesh m_DebugMeshPointLight;
static Mesh m_DebugMeshSpotLight;

void LightingManager::Init(RenderBackend& renderBackend)
{
	if (m_IsInitialized) return;

	m_Lights.resize(kMaxLightsCount);

	m_LightsBufferGPU.debugName = "Lighting Objects Storage Buffer";
	m_LightsBufferGPU.desc.usageFlags = BufferUsage::BU_STORAGE_BUFFER;
	m_LightsBufferGPU.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
	m_LightsBufferGPU.desc.sizeBytes = sizeof(Light) * kMaxLightsCount;

	m_LightsCountBufferGPU.debugName = "Lighting Objects Count Uniform Buffer";
	m_LightsCountBufferGPU.desc.usageFlags = BufferUsage::BU_UNIFORM_BUFFER;
	m_LightsCountBufferGPU.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
	m_LightsCountBufferGPU.desc.sizeBytes = sizeof(m_ActiveLightsCount);

	renderBackend.CreateBuffer(m_LightsBufferGPU, m_Lights.data(), kMaxLightsCount * sizeof(Light));
	renderBackend.CreateBuffer(m_LightsCountBufferGPU, &m_ActiveLightsCount, sizeof(m_ActiveLightsCount));

	GetOrCreateDescriptorSetLayout(renderBackend);

	m_DescriptorSet.debugName = "Lighting Objects Descriptor Set";
	m_DescriptorSet.AssignLayout(s_DescriptorSetLayout);
	renderBackend.CreateDescriptorSet(m_DescriptorSet);
	m_DescriptorSet.WriteDescriptorBindingData(0, { { m_LightsBufferGPU.GetGfxApiResourceHandle() , 0, m_LightsBufferGPU.desc.sizeBytes } });
	m_DescriptorSet.WriteDescriptorBindingData(1, { { m_LightsCountBufferGPU.GetGfxApiResourceHandle() , 0, m_LightsCountBufferGPU.desc.sizeBytes } });
	renderBackend.UpdateDescriptorSet(m_DescriptorSet);

	/* Persistently map lights buffers as they might be updated often */
	renderBackend.mapBuffer(m_LightsBufferGPU, 0, m_LightsBufferGPU.desc.sizeBytes);
	renderBackend.mapBuffer(m_LightsCountBufferGPU, 0, m_LightsCountBufferGPU.desc.sizeBytes);

	m_IsInitialized = true;
}

int LightingManager::AddLight(const Light& light)
{
	ENGINE_ASSERT(m_IsInitialized);

	size_t index = m_ActiveLightsCount;
	if (m_ActiveLightsCount >= kMaxLightsCount)
	{
		LOG_ERROR("Cannot add light : kMaxLightsCount ({}) exceeded.", kMaxLightsCount);
		return -1;
	}
	else
	{
		m_Lights[index] = light;
		m_ActiveLightsCount++;
	}

	return index;
}

Light* LightingManager::GetLight(int index)
{
	if (index >= 0 && index < m_ActiveLightsCount)
	{
		return &m_Lights[index];
	}

	return nullptr;
}

unsigned int LightingManager::GetLightsCount()
{
	return m_ActiveLightsCount;
}

void LightingManager::Update()
{
	CPUTimer::Start("LightingManager::Update()");
	memcpy(m_LightsBufferGPU.mapPtr, m_Lights.data(), kMaxLightsCount * sizeof(Light));
	memcpy(m_LightsCountBufferGPU.mapPtr, &m_ActiveLightsCount, sizeof(m_ActiveLightsCount));
	CPUTimer::Stop("LightingManager::Update()");
}

int LightingManager::AddPointLight()
{
	return AddLight({ .type = LIGHT_TYPE_POINTLIGHT });
}

int LightingManager::AddSpotLight()
{
	return AddLight({ .type = LIGHT_TYPE_SPOTLIGHT });
}

int LightingManager::AddDirectionalLight()
{
	return AddLight({ .type = LIGHT_TYPE_DIRECTIONAL, .color { 0.8f, 0.8f, 0.8f }, .direction { 0.0f, 1.0f, 0.0f } });
}

DescriptorSetLayout const & LightingManager::GetOrCreateDescriptorSetLayout(RenderBackend& renderBackend)
{
	static bool s_hasCreatedDescriptorSetLayout = false;

	if (not s_hasCreatedDescriptorSetLayout)
	{
		s_DescriptorSetLayout.debugName = "Lights Manager Descriptor Set Layout";
		s_DescriptorSetLayout.bindings = { 
			{ "Lights array", 0, 1, DescriptorType::STORAGE_BUFFER, ShaderStage::SHADER_STAGE_FRAGMENT },
			{ "Lights count", 1, 1, DescriptorType::UNIFORM_BUFFER, ShaderStage::SHADER_STAGE_FRAGMENT },
		};
		renderBackend.CreateDescriptorSetLayout(s_DescriptorSetLayout);
		s_hasCreatedDescriptorSetLayout = true;
	}

	return s_DescriptorSetLayout;
}

Mesh& LightingManager::GetDebugMesh(const Light& light)
{
	if (light.type == LIGHT_TYPE_SPOTLIGHT)
	{
		return m_DebugMeshSpotLight;
	}

	// default
	return m_DebugMeshPointLight;
}

DescriptorSet const &  LightingManager::GetDescriptorSet()
{
	return m_DescriptorSet;
}

glm::vec4 LightingManager::GetDefaultSpotLightDirection()
{
	return glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
}

glm::vec4 LightingManager::GetDefaultDirectionalLightDirection()
{
	return glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
}
