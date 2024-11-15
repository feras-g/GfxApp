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
	if (m_InstanceCount + 1 < kMaxInstancesPerMesh)
	{
		m_InstanceCount += 1;
		shaderInfo.model[m_InstanceCount - 1] = modelInstance;
		memcpy(m_ShaderInfoGPUBuffer.mapPtr, shaderInfo.model.data(), sizeof(shaderInfo));
	}
}

DescriptorSetLayout& Mesh::getOrCreateDescriptorSetLayout(RenderBackend& renderBackend)
{
	if (not s_MeshDescriptorSetLayout.gfxApiResourceHandle.isValid())
	{
		DescriptorBinding m_MeshInfoDescriptorBinding;

		m_MeshInfoDescriptorBinding.debugName = "Descriptor Binding : Mesh Info UBO";
		m_MeshInfoDescriptorBinding.descriptorCount = 1;
		m_MeshInfoDescriptorBinding.descriptorType = DescriptorType::STORAGE_BUFFER;
		m_MeshInfoDescriptorBinding.shaderStages = ShaderStageFlag::SHADER_STAGE_VERTEX;
		m_MeshInfoDescriptorBinding.bufferDescriptorData = { { m_ShaderInfoGPUBuffer.gfxApiResourceHandle, 0, m_ShaderInfoGPUBuffer.desc.sizeBytes } };

		s_MeshDescriptorSetLayout.bindings =
		{
			m_MeshInfoDescriptorBinding
		};

		renderBackend.createDescriptorSetLayout(s_MeshDescriptorSetLayout);
	}

	return s_MeshDescriptorSetLayout;
}

