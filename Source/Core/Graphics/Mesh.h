#pragma once

#include <Core/Graphics/Material.h>
#include <Core/Graphics/GraphicsResources.hpp>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <span>

#include <Core/Graphics/ShaderArraySizesDefinitions.h>
#include <Core/Graphics/Components/RenderBackend.h>
#include <Core/Graphics/Triangle.hpp>


class RenderBackend;

class Mesh
{
public:

	template<typename T>
	void createFromData(RenderBackend& renderBackend, std::span<T> vertices, std::span<uint32_t> indices, std::span<TriangleIndices> triangles);
	void addInstance(glm::mat4 modelInstance);

	constexpr uint32_t getInstanceCount() const { return m_InstanceCount; }
	constexpr uint32_t getVertexCount() const { return m_VertexCount; }
	constexpr uint32_t getIndexCount() const { return m_IndexCount; }

	Buffer& getVertexBuffer();
	Buffer& getIndexBuffer();
	DescriptorSet& getDescriptorSet();
	DescriptorSetLayout& getOrCreateDescriptorSetLayout(RenderBackend& renderBackend);
protected:
	
	struct ShaderInfo
	{
		std::array<glm::mat4, kMaxInstancesPerMesh> model { glm::identity<glm::mat4>() };
	} shaderInfo;

	Buffer m_VertexBuffer;
	uint32_t m_VertexCount = 0;

	bool hasIndices = false;
	Buffer m_IndexBuffer;
	uint32_t m_IndexCount = 0;

	uint32_t m_InstanceCount = 1;
	Buffer m_ShaderInfoGPUBuffer;
	Material m_Material;

	DescriptorSet m_DescriptorSet;
	static inline DescriptorSetLayout s_MeshDescriptorSetLayout;

	std::vector<Triangle> m_Triangles;
	uint32_t m_TriangleCount = 0;
};

template<typename T>
void Mesh::createFromData(RenderBackend& renderBackend, const std::span<T> vertices, const std::span<uint32_t> indices, const std::span<TriangleIndices> triangles)
{
	ENGINE_ASSERT(not indices.empty());
	m_VertexBuffer.desc.usageFlags = BufferDesc::Usage::VERTEX_BUFFER;
	m_VertexBuffer.desc.sizeBytes = vertices.size() * sizeof(T);
	renderBackend.createBuffer(m_VertexBuffer, vertices.data(), vertices.size() * sizeof(T));
	m_VertexCount = static_cast<uint32_t>(vertices.size());

	m_ShaderInfoGPUBuffer.debugName = "Mesh Info";
	m_ShaderInfoGPUBuffer.desc.usageFlags = BufferDesc::Usage::STORAGE_BUFFER;
	m_ShaderInfoGPUBuffer.desc.sizeBytes = sizeof(shaderInfo);
	m_ShaderInfoGPUBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
	renderBackend.createBuffer(m_ShaderInfoGPUBuffer, &shaderInfo, sizeof(shaderInfo));

	if (not indices.empty())
	{
		hasIndices = true;
		m_IndexBuffer.desc.usageFlags = BufferDesc::Usage::INDEX_BUFFER;
		m_IndexBuffer.desc.sizeBytes = indices.size() * sizeof(uint32_t);
		renderBackend.createBuffer(m_IndexBuffer, indices.data(), indices.size() * sizeof(uint32_t));
		m_IndexCount = static_cast<uint32_t>(indices.size());
	}

	if (not triangles.empty())
	{
		m_Triangles.resize(triangles.size());
		m_TriangleCount = triangles.size();

		for (size_t i = 0; i < triangles.size(); i++)
		{
			m_Triangles[i].p0 = vertices[triangles[i].idx0].position;
			m_Triangles[i].p1 = vertices[triangles[i].idx1].position;
			m_Triangles[i].p2 = vertices[triangles[i].idx2].position;
		}
	}


	/* Create descriptor set layout once */
	m_DescriptorSet.desc.layout = getOrCreateDescriptorSetLayout(renderBackend);

	renderBackend.createDescriptorSet(m_DescriptorSet);
}