#include "Mesh.h"

#include <Core/Graphics/VertexDesc.hpp>

DescriptorBinding& Mesh::getDescriptorBinding()
{
	return m_DescriptorBinding;
}

Buffer& Mesh::getVertexBuffer()
{
	return m_VertexBuffer;
}

Buffer& Mesh::getIndexBuffer()
{
	return m_IndexBuffer;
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
