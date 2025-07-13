#include "Mesh.h"

#include <Core/Graphics/VertexDesc.hpp>
#include <Core/Graphics/ShaderDefinitions/Material.h>

Buffer& Mesh::GetVertexBuffer()
{
	ENGINE_ASSERT(m_VertexBuffer.IsValid());
	return m_VertexBuffer;
}

Buffer& Mesh::GetIndexBuffer()
{
	ENGINE_ASSERT(m_IndexBuffer.IsValid());
	return m_IndexBuffer;
}

DescriptorSet& Mesh::GetDescriptorSet()
{
	ENGINE_ASSERT(m_DescriptorSet.IsValid());
	return m_DescriptorSet;
}

void Mesh::setMaterialAndTextureDescriptors(RenderBackend& renderBackend, const BufferDescriptor& materialsBufferDescriptor, const std::vector<ImageDescriptor>& textureDescriptors)
{
	m_DescriptorSet.WriteDescriptorBindingData(MATERIALS_BUFFER_BINDING_INDEX, { materialsBufferDescriptor });
	m_DescriptorSet.WriteDescriptorBindingData(BINDLESS_TEXTURES_BINDING_INDEX, textureDescriptors);
	renderBackend.UpdateDescriptorSet(m_DescriptorSet);
}

size_t Mesh::AddInstance(glm::mat4 modelInstance)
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

void Mesh::UpdateGPUInstanceBuffer()
{
	memcpy(m_MeshInstanceBufferGPU.mapPtr, m_MeshInstanceBufferCPU.data(), m_MeshInstanceBufferCPU.size() * sizeof(MeshInstanceData));
}

void Mesh::draw(RenderBackend& renderBackend, CommandBuffer cmdBuffer) const
{
	renderBackend.DrawIndexed(m_IndexCount, m_InstanceCount, 0, 0);
}

void Mesh::updateInstanceData(RenderBackend& renderBackend, size_t instanceIndex, MeshInstanceData instanceData)
{
	/* Update CPU buffer */
	m_MeshInstanceBufferCPU[instanceIndex] = instanceData;

	/* Update GPU buffer */
	renderBackend.mapBuffer(m_MeshInstanceBufferGPU, 0, m_MeshInstanceBufferGPU.desc.sizeBytes);
	memcpy(static_cast<MeshInstanceData*>(m_MeshInstanceBufferGPU.mapPtr) + (instanceIndex * sizeof(MeshInstanceData)), &m_MeshInstanceBufferCPU[instanceIndex], sizeof(MeshInstanceData));
}

MeshInstanceData& Mesh::getInstanceData(size_t instanceIndex)
{
	return m_MeshInstanceBufferCPU[instanceIndex];
}

DescriptorSetLayout& Mesh::GetOrCreateDescriptorSetLayout(RenderBackend& renderBackend)
{
	static uint32_t defaultTextureDescriptorArraySize = 512;
	DescriptorBinding instanceBufferBinding = { "Per Mesh Instance Data Binding", PER_INSTANCE_DATA_BINDING_INDEX, 1,  DescriptorType::STORAGE_BUFFER, ShaderStage::SHADER_STAGE_VERTEX };
	DescriptorBinding materialsBufferBinding = { "Materials", MATERIALS_BUFFER_BINDING_INDEX, 1,  DescriptorType::STORAGE_BUFFER, ShaderStage::SHADER_STAGE_FRAGMENT };
	DescriptorBinding bindlessTexturesBinding = { "Bindless Textures", BINDLESS_TEXTURES_BINDING_INDEX, defaultTextureDescriptorArraySize, DescriptorType::COMBINED_IMAGE_SAMPLER, ShaderStage::SHADER_STAGE_FRAGMENT };

	if (not s_MeshDescriptorSetLayout.IsValid())
	{
		s_MeshDescriptorSetLayout.debugName = "Mesh Descriptor Set Layout";
		s_MeshDescriptorSetLayout.bindings = { instanceBufferBinding, materialsBufferBinding, bindlessTexturesBinding };
		renderBackend.CreateDescriptorSetLayout(s_MeshDescriptorSetLayout);
	}

	return s_MeshDescriptorSetLayout;
}

std::vector<MeshPrimitive>& Mesh::GetSubMeshList()
{
	return m_SubMeshes;
}
