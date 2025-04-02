#pragma once

#include <Core/Graphics/GraphicsResources.hpp>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <span>

#include <Core/Graphics/ShaderArraySizesDefinitions.h>
#include <Core/Graphics/Components/RenderBackend.h>
#include <Core/Graphics/Triangle.hpp>
#include <Core/Graphics/GraphicsResources.hpp>
#include <Core/Graphics/BVH.hpp>

class RenderBackend;

struct MeshInstanceData
{
	glm::mat4 model;
};

struct MeshPushConstant
{
	glm::mat4 worldMatrix;
	glm::vec4 debugColor;
	uint32_t materialId;
};


class Mesh
{
public:
	Mesh() :m_MaxInstanceCount(kMaxInstancesPerMesh) { m_MeshInstanceBufferCPU.resize(kMaxInstancesPerMesh); }
	Mesh(size_t maxInstanceCount) : m_MaxInstanceCount(maxInstanceCount) { m_MeshInstanceBufferCPU.resize(maxInstanceCount); }

	/*
	 *	Creates the vertex, index, triangle buffer and descriptor set for the mesh
	 * 
	 *	@param name			The mesh name
	 *	@param vertices		The mesh vertices
	 *	@param indices		The mesh indices
	 *	@param triangles	The mesh triangles, in triplets of indices
	 */
	template<typename T>
	void createFromData(RenderBackend& renderBackend, const char* name, const std::vector<T>& vertices, const std::vector<uint32_t>& indices, const  std::vector<TriangleIndices>& triangles, glm::mat4 modelMatrix = glm::identity<glm::mat4>());

	size_t addInstance(glm::mat4 modelInstance);
	void clearInstances();
	void updateGPUInstanceBuffer();
	constexpr uint32_t getInstanceCount() const { return m_InstanceCount; }
	constexpr uint32_t getVertexCount() const { return m_VertexCount; }
	constexpr uint32_t getIndexCount() const { return m_IndexCount; }

	void draw(RenderBackend& renderBackend, CommandBuffer cmdBuffer) const;

	/*
	 *	Updates a single instance's dta
	 *
	 *	@param renderBackend The render backend, needed to update the instance buffer
	 *  @param instanceIndex The index of the instance in the instance buffer
	 *  @param instanceData	 The new instance data
	 */
	void updateInstanceData(RenderBackend& renderBackend, size_t instanceIndex, MeshInstanceData instanceData);

	MeshInstanceData & getInstanceData(size_t instanceIndex);

	Buffer& getVertexBuffer();
	Buffer& getIndexBuffer();
	DescriptorSet& getDescriptorSet();
	static DescriptorSetLayout& getOrCreateDescriptorSetLayout(RenderBackend& renderBackend);

	static inline PushConstantRange pushConstantRange
	{
		0, sizeof(MeshPushConstant), (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT)
	};


protected:

	/* 
	 *	Store information about each instance of this mesh
	 */
	std::vector<MeshInstanceData> m_MeshInstanceBufferCPU;

	Buffer m_VertexBuffer;
	uint32_t m_VertexCount = 0;

	bool hasIndexBuffer = false;
	Buffer m_IndexBuffer;
	uint32_t m_IndexCount = 0;

	uint32_t m_InstanceCount = 0;

	/* Holds information specific to an instance of this mesh */
	Buffer m_MeshInstanceBufferGPU;

	/* Holds lightweight information about the different materials used by this mesh*/
	Buffer m_MeshMaterialsGPUBuffer;

	DescriptorSet m_DescriptorSet;
	static inline DescriptorSetLayout s_MeshDescriptorSetLayout;

	std::vector<Triangle> m_Triangles;

	uint32_t m_TriangleCount = 0;

	size_t m_MaxInstanceCount;

	enum Bindings
	{
		INSTANCE_BUFFER_BINDING = 0,
	};

	/* Experimental */
	BVH m_bvh;
};

template<typename T>
void Mesh::createFromData(RenderBackend& renderBackend, const char* name, const std::vector<T>& vertices, const std::vector<uint32_t>& indices, const  std::vector<TriangleIndices>& triangles, glm::mat4 modelMatrix)
{
	ENGINE_ASSERT(not indices.empty());
	ENGINE_ASSERT(name);

	m_VertexBuffer.debugName = (std::string(name) + " Vertices").c_str();
	m_VertexBuffer.desc.usageFlags = BufferDesc::Usage::VERTEX_BUFFER;
	m_VertexBuffer.desc.sizeBytes = vertices.size() * sizeof(T);
	renderBackend.createBuffer(m_VertexBuffer, vertices.data(), vertices.size() * sizeof(T));
	m_VertexCount = static_cast<uint32_t>(vertices.size());

	if (not indices.empty())
	{
		hasIndexBuffer = true;
		m_IndexBuffer.debugName = (std::string(name) + " Indices").c_str();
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
		// m_bvh.build(m_Triangles);
	}

	/* Create the different GPU Buffer that might be accessed through the descriptor set */

	/* Instance info buffer */
	m_MeshInstanceBufferGPU.debugName = "Mesh Instances";
	m_MeshInstanceBufferGPU.desc.usageFlags = BufferDesc::Usage::STORAGE_BUFFER;
	m_MeshInstanceBufferGPU.desc.sizeBytes = kMaxInstancesPerMesh * sizeof(MeshInstanceData);
	m_MeshInstanceBufferGPU.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
	renderBackend.createBuffer(m_MeshInstanceBufferGPU, m_MeshInstanceBufferCPU.data(), m_MeshInstanceBufferCPU.size() * sizeof(MeshInstanceData));

	addInstance(modelMatrix);
	updateGPUInstanceBuffer();

	m_DescriptorSet.debugName = "Mesh Geometry";

	/* Create descriptor set layout once */
	m_DescriptorSet.assignLayout(getOrCreateDescriptorSetLayout(renderBackend));

	/* Update descriptor set */
	m_DescriptorSet.writeDescriptorBindingData(0, { { m_MeshInstanceBufferGPU.gfxApiResourceHandle, 0, m_MeshInstanceBufferGPU.desc.sizeBytes } });

	renderBackend.createDescriptorSet(m_DescriptorSet);
	renderBackend.updateDescriptorSet(m_DescriptorSet);
}