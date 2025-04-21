#pragma once

#include <Core/Graphics/GraphicsResources.hpp>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <span>

#include <Core/EngineConfig.hpp>
#include <Core/Graphics/ShaderArraySizesDefinitions.h>
#include <Core/Graphics/Components/RenderBackend.h>
#include <Core/Graphics/ShaderDefinitions/Material.h>
#include <Core/Graphics/Triangle.hpp>
#include <Core/Graphics/GraphicsResources.hpp>
#include <Core/Graphics/BVH.hpp>
#include <Core/Image.h>

class RenderBackend;

struct MeshInstanceData
{
	glm::mat4 model;
};

/*
	A submesh is a view into a vertex/index buffer.
*/
struct SubMesh
{
	uint32_t firstVertex = 0;
	uint32_t vertexCount = 0;
	uint32_t firstIndex = 0;
	uint32_t indexCount = 0;
	uint32_t materialId = 0;

	glm::vec4 debugColor{ 1.0f, 1.0f, 1.0f, 1.0f };

	AABB aabb;

	struct PushConstant
	{
		glm::mat4 worldMatrix;
		glm::vec4 debugColor;
		uint32_t materialId;
	};

	static inline PushConstantRange pushConstantRange
	{
		0, sizeof(PushConstant), (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT)
	};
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
	 *	@param subMeshes	The subMeshes, if empty, the mesh is drawn with the default vertex/index count
	 */
	template<typename T>
	void createFromData(RenderBackend& renderBackend, const std::string& name, const std::vector<T>& vertices, const std::vector<uint32_t>& indices, const  std::vector<TriangleIndices>& triangles, const std::vector<SubMesh> subMeshes = {});

	/*
	*	Updates the meshe's descriptor set with Material information and bindless texture array
	*/
	void setMaterialAndTextureDescriptors(RenderBackend& renderBackend, const BufferDescriptor& materialsBufferDescriptor, const std::vector<ImageDescriptor>& textureDescriptors);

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

	std::vector<SubMesh> getSubMeshList();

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

	Material m_DefaultMaterial;
	Buffer m_DefaultMaterialGPUBuffer;
	Texture m_DefaultTexture;

	bool m_hasCreatedDefaultResources = false;

	/* Experimental */
	BVH m_bvh;

	std::vector<SubMesh> m_SubMeshes;
};

template<typename T>
void Mesh::createFromData(RenderBackend& renderBackend, const std::string& name, const std::vector<T>& vertices, const std::vector<uint32_t>& indices, const  std::vector<TriangleIndices>& triangles, const std::vector<SubMesh> subMeshes)
{
	ENGINE_ASSERT(not indices.empty());

	m_SubMeshes = subMeshes;

	std::string vertexBufferName = name + "Vertex Buffer";

	m_VertexBuffer.debugName = vertexBufferName.c_str();
	m_VertexBuffer.desc.usageFlags = BufferDesc::Usage::VERTEX_BUFFER;
	m_VertexBuffer.desc.sizeBytes = vertices.size() * sizeof(T);
	renderBackend.createBuffer(m_VertexBuffer, vertices.data(), vertices.size() * sizeof(T));
	m_VertexCount = static_cast<uint32_t>(vertices.size());

	if (not indices.empty())
	{
		std::string indexBufferName = name + "Index Buffer";

		hasIndexBuffer = true;
		m_IndexBuffer.debugName = indexBufferName.c_str();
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

	if (not m_hasCreatedDefaultResources)
	{
		/* Materials */
		constexpr size_t defaultMaterialCount = 1;
		m_DefaultMaterialGPUBuffer.debugName = "Mesh Materials";
		m_DefaultMaterialGPUBuffer.desc.usageFlags = BufferDesc::Usage::STORAGE_BUFFER;
		m_DefaultMaterialGPUBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_DEVICE_LOCAL;
		m_DefaultMaterialGPUBuffer.desc.sizeBytes = sizeof(Material) * defaultMaterialCount;
		renderBackend.createBuffer(m_DefaultMaterialGPUBuffer, &m_DefaultMaterial, sizeof(Material) * defaultMaterialCount);

		/* Textures */
		Image defaultImage;
		defaultImage.loadFromFile(EngineConfig::getAssetsBasePath() + "/Images/" + "default.png");
		m_DefaultTexture.debugName = "Default Texture";
		m_DefaultTexture.desc.width = (uint32_t)defaultImage.imageInfo.width;
		m_DefaultTexture.desc.height = (uint32_t)defaultImage.imageInfo.height;
		m_DefaultTexture.desc.format = Format::R8G8B8A8_UNORM;
		m_DefaultTexture.desc.imageLayout = ImageLayout::UNDEFINED;
		m_DefaultTexture.desc.imageAspect = ImageAspect::ASPECT_COLOR;
		m_DefaultTexture.desc.imageType = ImageType::TEXTURE_2D;
		m_DefaultTexture.desc.imageUsage = ImageUsage::USAGE_SAMPLED;
		m_DefaultTexture.sampler = renderBackend.GetSampler(SamplerType::CLAMP_LINEAR);
		renderBackend.createTexture(m_DefaultTexture, defaultImage.getDataPtr(), defaultImage.getSizeBytes(), true);
	}

	ImageDescriptor defaultTextureDescriptor
	{
		.imageHandle = m_DefaultTexture.gfxApiResourceHandle,
		.imageLayout = ImageLayout::SHADER_READ_ONLY,
		.sampler = m_DefaultTexture.sampler,
	};

	BufferDescriptor materialsBufferDescriptor = { m_DefaultMaterialGPUBuffer.gfxApiResourceHandle, 0, m_DefaultMaterialGPUBuffer.desc.sizeBytes };

	addInstance(glm::identity<glm::mat4>());
	updateGPUInstanceBuffer();

	m_DescriptorSet.debugName = "Mesh Geometry";

	/* Create descriptor set layout once */
	m_DescriptorSet.assignLayout(getOrCreateDescriptorSetLayout(renderBackend));

	/* Update descriptor set */
	m_DescriptorSet.writeDescriptorBindingData(PER_INSTANCE_DATA_BINDING_INDEX, { { m_MeshInstanceBufferGPU.gfxApiResourceHandle, 0, m_MeshInstanceBufferGPU.desc.sizeBytes } });
	m_DescriptorSet.writeDescriptorBindingData(MATERIALS_BUFFER_BINDING_INDEX, { { m_DefaultMaterialGPUBuffer.gfxApiResourceHandle, 0, m_DefaultMaterialGPUBuffer.desc.sizeBytes } });
	m_DescriptorSet.writeDescriptorBindingData(BINDLESS_TEXTURES_BINDING_INDEX, { defaultTextureDescriptor });

	renderBackend.createDescriptorSet(m_DescriptorSet);
	renderBackend.updateDescriptorSet(m_DescriptorSet);
}