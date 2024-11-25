#include "Mesh.h"

#include <Core/Graphics/VertexDesc.hpp>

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

void Mesh::addInstance(glm::mat4 modelInstance)
{
	if (m_InstanceCount + 1 < m_MaxInstanceCount)
	{
		m_InstanceCount += 1;
		instanceInfo.model[m_InstanceCount - 1] = modelInstance;
	}
}

void Mesh::updateGPUInstanceBuffer()
{
	memcpy(m_MeshInstanceDataGPUBuffer.mapPtr, instanceInfo.model.data(), instanceInfo.sizeInBytes());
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

		renderBackend.createDescriptorSetLayout(s_MeshDescriptorSetLayout);
	}

	return s_MeshDescriptorSetLayout;
}

