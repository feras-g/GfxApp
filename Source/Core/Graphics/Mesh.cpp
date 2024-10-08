#include "Mesh.h"

#include <Core/Graphics/Components/RenderBackend.h>

void Mesh::createFromData(RenderBackend& renderBackend, std::span<VertexDesc::Element> vertices)
{
	m_VertexBuffer.desc.usageFlags = BufferDesc::Usage::VERTEX_BUFFER;
	m_VertexBuffer.desc.sizeBytes = vertices.size() * sizeof(VertexDesc::Element);
	renderBackend.createBuffer(m_VertexBuffer, vertices.data(), vertices.size() * sizeof(VertexDesc::Element));

	m_VertexCount = static_cast<uint32_t>(vertices.size());

	m_ShaderInfoGPUBuffer.debugName = "Mesh Info";
	m_ShaderInfoGPUBuffer.desc.usageFlags = BufferDesc::Usage::UNIFORM_BUFFER ;
	m_ShaderInfoGPUBuffer.desc.sizeBytes = sizeof(shaderInfo);
	m_ShaderInfoGPUBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
	renderBackend.createBuffer(m_ShaderInfoGPUBuffer, &shaderInfo, sizeof(shaderInfo));

	m_DescriptorBinding.debugName = "Descriptor Binding : Mesh Info UBO";
	m_DescriptorBinding.descriptorCount = 1;
	m_DescriptorBinding.descriptorType = DescriptorType::UNIFORM_BUFFER;
	m_DescriptorBinding.shaderStages = ShaderStageFlag::SHADER_STAGE_VERTEX;
	m_DescriptorBinding.bufferDescriptorData = { { m_ShaderInfoGPUBuffer.gfxApiResourceHandle, 0, m_ShaderInfoGPUBuffer.desc.sizeBytes }};
}

DescriptorBinding& Mesh::getDescriptorBinding()
{
	return m_DescriptorBinding;
}

Buffer& Mesh::getVertexBuffer()
{
	return m_VertexBuffer;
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
