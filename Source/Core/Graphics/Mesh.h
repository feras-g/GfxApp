#pragma once

#include <string>
#include <memory>

#include <glm/mat4x4.hpp>
#include <glm/ext/matrix_transform.hpp>

#include <Core/Graphics/ShaderArraySizesDefinitions.h>
#include <Core/Graphics/Descriptors.hpp>
#include <Core/Graphics/Buffer.hpp>
#include <Core/Graphics/MeshPrimitive.hpp>
#include <Core/Graphics/BVH.hpp>
#include <Core/Graphics/ShaderDefinitions/Material.h>
#include <Core/Graphics/CommandBuffer.hpp>
#include <Core/Util/Assert.hpp>
#include <Core/Graphics/RenderBackends/RenderBackend.h>
#include <Core/Graphics/DescriptorSet.hpp>
#include <Core/Graphics/VertexDesc.hpp>

class RenderBackend;

struct MeshInstanceData
{
	glm::mat4 model;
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
	 *	@param subMeshes	The subMeshes, if empty, the mesh is drawn using the vertex/index count
	 */
	template<typename T>
	void CreateFromData(RenderBackend& renderBackend, const std::string& name, const std::vector<T>& vertices, const std::vector<uint32_t>& indices, const  std::vector<TriangleIndices>& triangles, const std::vector<MeshPrimitive> subMeshes = {});

	/*
	*	Updates the meshe's descriptor set with Material information and bindless texture array
	*/
	void SetMaterialAndTextureDescriptors(RenderBackend& renderBackend, const BufferDescriptor& materialsBufferDescriptor, const std::vector<ImageDescriptor>& textureDescriptors);

	size_t AddInstance(glm::mat4 modelInstance);
	void ClearInstances();
	void UpdateGPUInstanceBuffer();
	constexpr uint32_t GetInstanceCount() const { return m_InstanceCount; }
	constexpr uint32_t GetVertexCount() const { return m_VertexCount; }
	constexpr uint32_t GetIndexCount() const { return m_IndexCount; }

	void Draw(RenderBackend& renderBackend, CommandBuffer cmdBuffer) const;

	/*
	 *	Updates a single instance's data
	 *
	 *	@param renderBackend The render backend, needed to update the instance buffer
	 *  @param instanceIndex The index of the instance in the instance buffer
	 *  @param instanceData	 The new instance data
	 */
	void UpdateInstanceData(RenderBackend& renderBackend, size_t instanceIndex, MeshInstanceData instanceData);

	MeshInstanceData & getInstanceData(size_t instanceIndex);

	Buffer& GetVertexBuffer();
	Buffer& GetIndexBuffer();
	DescriptorSet& GetDescriptorSet();
	static DescriptorSetLayout& GetOrCreateDescriptorSetLayout(RenderBackend& renderBackend);

	std::vector<MeshPrimitive>& GetSubMeshList();

	bool IsSkinned() { return m_IsSkinned; }
	void CreateSkinnedMeshDescriptorSet(RenderBackend& renderBackend);
	Buffer& GetJointsGPUBuffer();
	DescriptorSet& GetJointsDescriptorSet();
	static DescriptorSetLayout& GetOrCreateSkinnedMeshDescriptorSetLayout(RenderBackend& renderBackend);

protected:
	std::vector<glm::mat4> m_MeshJointMatrices;
	Buffer m_MeshJointsGPUBuffer;
	DescriptorSet m_JointsDescriptorSet;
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

	static inline const uint32_t PER_INSTANCE_DATA_BINDING_INDEX = 0;
	static inline const uint32_t MATERIALS_BUFFER_BINDING_INDEX = 1;
	static inline const uint32_t BINDLESS_TEXTURES_BINDING_INDEX = 2;

	/* Experimental */
	BVH m_bvh;

	std::vector<MeshPrimitive> m_SubMeshes;

	bool m_IsSkinned = false;
};

template<typename T>
void Mesh::CreateFromData(RenderBackend& renderBackend, const std::string& name, const std::vector<T>& vertices, const std::vector<uint32_t>& indices, const  std::vector<TriangleIndices>& triangles, const std::vector<MeshPrimitive> subMeshes)
{
	ENGINE_ASSERT(not indices.empty());
	ENGINE_ASSERT(not vertices.empty());

	if (std::is_same<T, StaticMeshVertex::Element>::value)
	{
		m_IsSkinned = false;
	}
	else if (std::is_same<T, SkinnedMeshVertex::Element>::value)
	{
		m_IsSkinned = true;
		const size_t maxJointsCount = 256;
		const size_t jointSizeBytes = sizeof(glm::mat4);
		m_MeshJointsGPUBuffer.debugName = "Mesh Skeletal Info";
		m_MeshJointsGPUBuffer.desc.usageFlags = BufferUsage::BU_STORAGE_BUFFER;
		m_MeshJointsGPUBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
		m_MeshJointsGPUBuffer.desc.sizeBytes = (uint32_t)(jointSizeBytes * maxJointsCount);
		renderBackend.CreateBuffer(m_MeshJointsGPUBuffer);
		renderBackend.MapBuffer(m_MeshJointsGPUBuffer, 0, m_MeshJointsGPUBuffer.desc.sizeBytes);
		CreateSkinnedMeshDescriptorSet(renderBackend);
	}

	m_SubMeshes = subMeshes;

	std::string vertexBufferName = name + "Vertex Buffer";

	m_VertexBuffer.debugName = vertexBufferName.c_str();
	m_VertexBuffer.desc.usageFlags = BufferUsage::BU_VERTEX_BUFFER;
	m_VertexBuffer.desc.sizeBytes = (uint32_t)(vertices.size() * sizeof(T));
	renderBackend.CreateBuffer(m_VertexBuffer, vertices.data(), vertices.size() * sizeof(T));
	m_VertexCount = static_cast<uint32_t>(vertices.size());

	if (not indices.empty())
	{
		std::string indexBufferName = name + "Index Buffer";

		hasIndexBuffer = true;
		m_IndexBuffer.debugName = indexBufferName.c_str();
		m_IndexBuffer.desc.usageFlags = BufferUsage::BU_INDEX_BUFFER;
		m_IndexBuffer.desc.sizeBytes = (uint32_t)(indices.size() * sizeof(uint32_t));
		renderBackend.CreateBuffer(m_IndexBuffer, indices.data(), indices.size() * sizeof(uint32_t));
		m_IndexCount = static_cast<uint32_t>(indices.size());
	}

	if (not triangles.empty())
	{
		m_Triangles.resize(triangles.size());
		m_TriangleCount = (uint32_t)triangles.size();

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
	m_MeshInstanceBufferGPU.desc.usageFlags = BufferUsage::BU_STORAGE_BUFFER;
	m_MeshInstanceBufferGPU.desc.sizeBytes = kMaxInstancesPerMesh * sizeof(MeshInstanceData);
	m_MeshInstanceBufferGPU.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
	renderBackend.CreateBuffer(m_MeshInstanceBufferGPU, m_MeshInstanceBufferCPU.data(), m_MeshInstanceBufferCPU.size() * sizeof(MeshInstanceData));

	static Material m_DefaultMaterial;
	static Buffer m_DefaultMaterialGPUBuffer;
	static bool m_hasCreatedDefaultResources = false;

	if (not m_hasCreatedDefaultResources)
	{
		/* Materials */
		constexpr size_t defaultMaterialCount = 1;
		m_DefaultMaterialGPUBuffer.debugName = "Mesh Materials";
		m_DefaultMaterialGPUBuffer.desc.usageFlags = BufferUsage::BU_STORAGE_BUFFER;
		m_DefaultMaterialGPUBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_DEVICE_LOCAL;
		m_DefaultMaterialGPUBuffer.desc.sizeBytes = sizeof(Material) * defaultMaterialCount;
		renderBackend.CreateBuffer(m_DefaultMaterialGPUBuffer, &m_DefaultMaterial, sizeof(Material) * defaultMaterialCount);

		m_hasCreatedDefaultResources = true;
	}

	ImageDescriptor defaultTextureDescriptor
	{
		.imageHandle = RenderBackend::defaultTexture.GetGfxApiResourceHandle(),
		.imageLayout = ImageLayout::SHADER_READ_ONLY,
		.sampler = RenderBackend::defaultTexture.sampler,
	};

	BufferDescriptor materialsBufferDescriptor = { m_DefaultMaterialGPUBuffer.GetGfxApiResourceHandle(), 0, m_DefaultMaterialGPUBuffer.desc.sizeBytes };

	AddInstance(glm::identity<glm::mat4>());
	UpdateGPUInstanceBuffer();

	m_DescriptorSet.debugName = "Mesh Geometry";

	/* Create descriptor set layout once */
	m_DescriptorSet.SetLayout(GetOrCreateDescriptorSetLayout(renderBackend));

	/* Update descriptor set */
	m_DescriptorSet.WriteDescriptorBindingData(PER_INSTANCE_DATA_BINDING_INDEX, { { m_MeshInstanceBufferGPU.GetGfxApiResourceHandle(), 0, m_MeshInstanceBufferGPU.desc.sizeBytes } });
	m_DescriptorSet.WriteDescriptorBindingData(MATERIALS_BUFFER_BINDING_INDEX, { { m_DefaultMaterialGPUBuffer.GetGfxApiResourceHandle(), 0, m_DefaultMaterialGPUBuffer.desc.sizeBytes } });
	m_DescriptorSet.WriteDescriptorBindingData(BINDLESS_TEXTURES_BINDING_INDEX, { defaultTextureDescriptor });

	renderBackend.CreateDescriptorSet(m_DescriptorSet);
	renderBackend.UpdateDescriptorSet(m_DescriptorSet);
}