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

void Mesh::SetMaterialAndTextureDescriptors(RenderBackend& renderBackend, const BufferDescriptor& materialsBufferDescriptor, const std::vector<ImageDescriptor>& textureDescriptors)
{
	m_DescriptorSet.WriteDescriptorBindingData(MATERIALS_BUFFER_BINDING_INDEX, { materialsBufferDescriptor });
	m_DescriptorSet.WriteDescriptorBindingData(BINDLESS_TEXTURES_BINDING_INDEX, textureDescriptors);
	renderBackend.UpdateDescriptorSet(m_DescriptorSet);
}

DescriptorSet& Mesh::GetJointsDescriptorSet()
{
	return m_JointsDescriptorSet;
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

void Mesh::ClearInstances()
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

void Mesh::Draw(RenderBackend& renderBackend, CommandBuffer cmdBuffer) const
{
	renderBackend.DrawIndexed(m_IndexCount, m_InstanceCount, 0, 0);
}

void Mesh::UpdateInstanceData(RenderBackend& renderBackend, size_t instanceIndex, MeshInstanceData instanceData)
{
	/* Update CPU buffer */
	m_MeshInstanceBufferCPU[instanceIndex] = instanceData;

	/* Update GPU buffer */
	renderBackend.MapBuffer(m_MeshInstanceBufferGPU, 0, m_MeshInstanceBufferGPU.desc.sizeBytes);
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

DescriptorSetLayout& Mesh::GetOrCreateSkinnedMeshDescriptorSetLayout(RenderBackend& renderBackend)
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


Buffer& Mesh::GetJointsGPUBuffer()
{
	return m_MeshJointsGPUBuffer;
}

void Mesh::CreateSkinnedMeshDescriptorSet(RenderBackend& renderBackend)
{
	/* Skinned Mesh Descriptor Set */
	if (m_IsSkinned)
	{
		BufferDescriptor jointsBufferDescriptor = { m_MeshJointsGPUBuffer.GetGfxApiResourceHandle(), 0, m_MeshJointsGPUBuffer.desc.sizeBytes };

		DescriptorSetLayout& jointsDescriptorSetLayout = GetOrCreateSkinnedMeshDescriptorSetLayout(renderBackend);

		m_JointsDescriptorSet.debugName = "Model with Skinning";

		DescriptorBinding jointsBufferBinding = { "Joints", 0, 1, DescriptorType::STORAGE_BUFFER, ShaderStage::SHADER_STAGE_VERTEX };
		m_JointsDescriptorSet.SetLayout(jointsDescriptorSetLayout);
		renderBackend.CreateDescriptorSet(m_JointsDescriptorSet);
		m_JointsDescriptorSet.WriteDescriptorBindingData(0, { jointsBufferDescriptor });
		renderBackend.UpdateDescriptorSet(m_JointsDescriptorSet);
	}
}
