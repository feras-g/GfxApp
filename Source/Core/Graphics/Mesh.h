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
#include <Core/Graphics/Material.h>
#include <Core/Graphics/GraphicsResources.hpp>
#include <Core/Graphics/BVH.hpp>

class RenderBackend;

class Mesh
{
public:
	Mesh() : instanceInfo(kMaxInstancesPerMesh), m_MaxInstanceCount(kMaxInstancesPerMesh) {}
	Mesh(size_t maxInstanceCount) : instanceInfo(maxInstanceCount), m_MaxInstanceCount(maxInstanceCount) {}


	/*
	 *	Creates the vertex, index, triangle buffer and descriptor set for the mesh
	 * 
	 *	@param vertices		The mesh vertices
	 *	@param indices		The mesh indices
	 *	@param triangles	The mesh triangles, in triplets of indices
	 */
	template<typename T>
	void createFromData(RenderBackend& renderBackend, std::span<const T> vertices, std::span<const uint32_t> indices, std::span<const TriangleIndices> triangles);
	void addInstance(glm::mat4 modelInstance);
	void updateGPUInstanceBuffer();
	constexpr uint32_t getInstanceCount() const { return m_InstanceCount; }
	constexpr uint32_t getVertexCount() const { return m_VertexCount; }
	constexpr uint32_t getIndexCount() const { return m_IndexCount; }

	Buffer& getVertexBuffer();
	Buffer& getIndexBuffer();
	DescriptorSet& getDescriptorSet();
	static DescriptorSetLayout& getOrCreateDescriptorSetLayout(RenderBackend& renderBackend);

protected:
	
	/* 
	 *	Store information about each instance of this mesh
	 */
	struct InstanceInfo
	{
		InstanceInfo(size_t maxInstanceCount)
		{
			model.resize(maxInstanceCount + 1);
		}

		std::vector<glm::mat4> model;

		constexpr size_t sizeInBytes()
		{
			return model.size() * sizeof(glm::mat4);
		}
	} instanceInfo;

	Buffer m_VertexBuffer;
	uint32_t m_VertexCount = 0;

	bool hasIndices = false;
	Buffer m_IndexBuffer;
	uint32_t m_IndexCount = 0;

	uint32_t m_InstanceCount = 1;

	/* Holds information specific to an instance of this mesh */
	Buffer m_MeshInstanceDataGPUBuffer;



	/* Holds lightweight information about the different materials used by this mesh*/
	Buffer m_MeshMaterialsGPUBuffer;

	DescriptorSet m_DescriptorSet;
	static inline DescriptorSetLayout s_MeshDescriptorSetLayout;

	std::vector<Triangle> m_Triangles;

	uint32_t m_TriangleCount = 0;

	size_t m_MaxInstanceCount;

	static enum Bindings
	{
		INSTANCE_BUFFER_BINDING = 0,
	};

	/* Experimental */
	BVH m_bvh;
};

template<typename T>
void Mesh::createFromData(RenderBackend& renderBackend, std::span<const T> vertices,std::span<const uint32_t> indices, std::span<const TriangleIndices> triangles)
{
	ENGINE_ASSERT(not indices.empty());

	m_VertexBuffer.desc.usageFlags = BufferDesc::Usage::VERTEX_BUFFER;
	m_VertexBuffer.desc.sizeBytes = vertices.size() * sizeof(T);
	renderBackend.createBuffer(m_VertexBuffer, vertices.data(), vertices.size() * sizeof(T));
	m_VertexCount = static_cast<uint32_t>(vertices.size());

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
			m_Triangles[i].computeCentroid();
		}

		/* Experimental : build the BVH */
		//m_bvh.build(m_Triangles);
	}

	/* Create the different GPU Buffer that might be accessed through the descriptor set */

	/* Instance info buffer */
	m_MeshInstanceDataGPUBuffer.debugName = "Mesh Instances Storage Buffer";
	m_MeshInstanceDataGPUBuffer.desc.usageFlags = BufferDesc::Usage::STORAGE_BUFFER;
	m_MeshInstanceDataGPUBuffer.desc.sizeBytes = instanceInfo.sizeInBytes();
	m_MeshInstanceDataGPUBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
	instanceInfo.model[0] = glm::identity<glm::mat4>();
	renderBackend.createBuffer(m_MeshInstanceDataGPUBuffer, instanceInfo.model.data(), instanceInfo.sizeInBytes());

	/* Create descriptor set layout once */
	m_DescriptorSet.desc.layout = getOrCreateDescriptorSetLayout(renderBackend);

	/* Update descriptor set */
	m_DescriptorSet.desc.layout.bindings[INSTANCE_BUFFER_BINDING].bufferDescriptorData = { { m_MeshInstanceDataGPUBuffer.gfxApiResourceHandle, 0, m_MeshInstanceDataGPUBuffer.desc.sizeBytes } };

	renderBackend.createDescriptorSet(m_DescriptorSet);
}