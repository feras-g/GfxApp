#pragma once

#include <Core/Graphics/Material.h>
#include <Core/Graphics/GraphicsResources.hpp>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <span>

#include <Core/Graphics/ShaderArraySizesDefinitions.h>

class RenderBackend;


struct VertexDesc
{
	struct Element
	{
		glm::vec4 pos;
		glm::vec2 uv;
	};

	static constexpr VertexInputBindingDesc binding
	{
		.index = 0,
		.stride = sizeof(Element),
		.inputRate = VertexInputRate::PER_VERTEX,
	};

	static constexpr VertexInputAttributeDesc attributePOS
	{
		.bindingIndex = 0,
		.location = 0,
		.offset = 0,
		.format = Format::R32G32B32A32_SFLOAT,
	};

	static constexpr VertexInputAttributeDesc attributeUV
	{
		.bindingIndex = 0,
		.location = 1,
		.offset = GetFormatSizeInBytes(attributePOS.format),
		.format = Format::R32G32_SFLOAT,
	};
};



class Mesh
{
public:
	void createFromData(RenderBackend& renderBackend, std::span<VertexDesc::Element> vertices);
	DescriptorBinding& getDescriptorBinding();
	Buffer& getVertexBuffer();

	void addInstance(glm::mat4 modelInstance);

	constexpr uint32_t getInstanceCount() const { return m_InstanceCount; }
	constexpr uint32_t getVertexCount() const { return m_VertexCount; }

protected:
	
	struct ShaderInfo
	{
		std::array<glm::mat4, kMaxInstancesPerMesh> model { glm::identity<glm::mat4>() };
	} shaderInfo;

	uint32_t m_VertexCount = 0;
	uint32_t m_InstanceCount = 1;
	Buffer m_ShaderInfoGPUBuffer;
	Buffer m_VertexBuffer;
	Material m_Material;
	DescriptorBinding m_DescriptorBinding;
};


