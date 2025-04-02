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
	renderBackend.bindVertexBuffer(cmdBuffer, m_VertexBuffer);

	if (hasIndexBuffer)
	{
		renderBackend.bindIndexBuffer(cmdBuffer, m_IndexBuffer);
		renderBackend.drawIndexed(m_IndexCount, m_InstanceCount, 0, 0);
	}
	else
	{
		renderBackend.draw(m_VertexCount, m_InstanceCount, 0, 0);
	}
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
	if (not s_MeshDescriptorSetLayout.gfxApiResourceHandle.isValid())
	{
		DescriptorBinding storageBufferBinding;
		storageBufferBinding.descriptorCount = 1;
		storageBufferBinding.descriptorType = DescriptorType::STORAGE_BUFFER;
		storageBufferBinding.shaderStages = ShaderStage::SHADER_STAGE_VERTEX;

		DescriptorBinding instanceDataBinding = storageBufferBinding;
		instanceDataBinding.debugName = "Mesh Instances Storage Buffer Binding";
		instanceDataBinding.bindingNumber = INSTANCE_BUFFER_BINDING;

		s_MeshDescriptorSetLayout.bindings =
		{
			instanceDataBinding,
		};

		s_MeshDescriptorSetLayout.debugName = "Mesh";

		renderBackend.createDescriptorSetLayout(s_MeshDescriptorSetLayout);
	}

	return s_MeshDescriptorSetLayout;
}