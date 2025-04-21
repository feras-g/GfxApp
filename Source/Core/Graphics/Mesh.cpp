#include "Mesh.h"

#include <Core/Graphics/VertexDesc.hpp>
#include <Core/Graphics/ShaderDefinitions/Material.h>

Buffer& Mesh::getVertexBuffer()
{
	return m_VertexBuffer;
}

Buffer& Mesh::getIndexBuffer()
{
	return m_IndexBuffer;
}

DescriptorSet& Mesh::getDescriptorSet()
{
	return m_DescriptorSet;
}

void Mesh::setMaterialAndTextureDescriptors(RenderBackend& renderBackend, const BufferDescriptor& materialsBufferDescriptor, const std::vector<ImageDescriptor>& textureDescriptors)
{
	m_DescriptorSet.writeDescriptorBindingData(MATERIALS_BUFFER_BINDING_INDEX, { materialsBufferDescriptor });
	m_DescriptorSet.writeDescriptorBindingData(BINDLESS_TEXTURES_BINDING_INDEX, textureDescriptors);
	renderBackend.updateDescriptorSet(m_DescriptorSet);
}

size_t Mesh::addInstance(glm::mat4 modelInstance)
{
	const size_t instanceIndex = m_InstanceCount;

	if (m_InstanceCount + 1 < m_MaxInstanceCount)
	{
		m_MeshInstanceBufferCPU[m_InstanceCount++].model = modelInstance;
	}

	return instanceIndex;
}

void Mesh::clearInstances()
{
	memset(m_MeshInstanceBufferGPU.mapPtr, 0, m_MeshInstanceBufferCPU.size() * sizeof(MeshInstanceData));
	m_InstanceCount = 0;
	m_MeshInstanceBufferCPU.clear();
	m_MeshInstanceBufferCPU.resize(m_MaxInstanceCount);
}

void Mesh::updateGPUInstanceBuffer()
{
	memcpy(m_MeshInstanceBufferGPU.mapPtr, m_MeshInstanceBufferCPU.data(), m_MeshInstanceBufferCPU.size() * sizeof(MeshInstanceData));
}

void Mesh::draw(RenderBackend& renderBackend, CommandBuffer cmdBuffer) const
{
	renderBackend.drawIndexed(m_IndexCount, m_InstanceCount, 0, 0);
}

void Mesh::updateInstanceData(RenderBackend& renderBackend, size_t instanceIndex, MeshInstanceData instanceData)
{
	/* Update CPU buffer */
	m_MeshInstanceBufferCPU[instanceIndex] = instanceData;

	/* Update GPU buffer */
	memcpy(static_cast<MeshInstanceData*>(m_MeshInstanceBufferGPU.mapPtr) + (instanceIndex * sizeof(MeshInstanceData)), &m_MeshInstanceBufferCPU[instanceIndex], sizeof(MeshInstanceData));
}

MeshInstanceData& Mesh::getInstanceData(size_t instanceIndex)
{
	return m_MeshInstanceBufferCPU[instanceIndex];
}

DescriptorSetLayout& Mesh::getOrCreateDescriptorSetLayout(RenderBackend& renderBackend)
{
	static uint32_t defaultTextureDescriptorArraySize = 2048;
	DescriptorBinding instanceBufferBinding = { "Per Mesh Instance Data Binding", PER_INSTANCE_DATA_BINDING_INDEX, 1,  DescriptorType::STORAGE_BUFFER, ShaderStage::SHADER_STAGE_VERTEX };
	DescriptorBinding materialsBufferBinding = { "Materials", MATERIALS_BUFFER_BINDING_INDEX, 1,  DescriptorType::STORAGE_BUFFER, ShaderStage::SHADER_STAGE_FRAGMENT };
	DescriptorBinding bindlessTexturesBinding = { "Bindless Textures", BINDLESS_TEXTURES_BINDING_INDEX, defaultTextureDescriptorArraySize, DescriptorType::COMBINED_IMAGE_SAMPLER, ShaderStage::SHADER_STAGE_FRAGMENT };

	if (not s_MeshDescriptorSetLayout.gfxApiResourceHandle.isValid())
	{
		s_MeshDescriptorSetLayout.debugName = "Mesh Descriptor Set Layout";
		s_MeshDescriptorSetLayout.bindings = { instanceBufferBinding, materialsBufferBinding, bindlessTexturesBinding };
		renderBackend.createDescriptorSetLayout(s_MeshDescriptorSetLayout);
	}

	return s_MeshDescriptorSetLayout;
}

std::vector<SubMesh> Mesh::getSubMeshList()
{
	return m_SubMeshes;
}
