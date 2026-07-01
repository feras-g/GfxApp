#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_MESHPRIMITIVE_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_MESHPRIMITIVE_HPP

#include <string>
#include <glm/mat4x4.hpp>

#include <Graphics/AABB.hpp>
#include <Graphics/PushConstantRange.hpp>

/*
	A mesh primitive is a slice into a vertex/index buffer describing a submesh.
*/
struct MeshPrimitive
{
	std::string name;

	uint32_t firstVertex = 0;
	uint32_t vertexCount = 0;
	uint32_t firstIndex = 0;
	uint32_t indexCount = 0;
	uint32_t materialId = 0;

	glm::vec3 debugColor{ 1.0f, 1.0f, 1.0f };

	AABB aabb;

	struct PushConstant
	{
		glm::mat4 worldMatrix;
		glm::vec3 debugColor;
		uint32_t materialId;
	};

	static inline PushConstantRange pushConstantRange
	{
		0, sizeof(PushConstant), (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT)
	};
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_MESHPRIMITIVE_HPP
