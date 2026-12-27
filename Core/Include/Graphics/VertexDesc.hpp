#pragma once

#include <Graphics/GraphicsEnums.hpp>
#include <Graphics/GraphicsPipelineStates.hpp>

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

struct Vertex
{
	/* Pos only */
	struct Element
	{
		glm::vec4 position{ 0.0f, 0.0f, 0.0f, 1.0f };
	};

	static inline std::array<VertexInputBindingDesc, 1> bindings
	{
		{
			0,								/* index */
			sizeof(Element),					/* stride */
			VertexInputRate::PER_VERTEX,	/* inputRate */
		}
	};

	static inline std::array<VertexInputAttributeDesc, 1> attributes
	{
		{
			/* Position */
			{
				0,													/* bindingIndex */
				0,													/* location */
				0,													/* offset */
				Format::R32G32B32A32_SFLOAT,						/* format */
			},
		}
	};
};

struct StaticMeshVertex
{
	/* Pos + Normal + Texcoord + Tangent */
	struct Element
	{
		glm::vec3 position{ 0.0f, 0.0f, 0.0f};
		glm::vec3 normal{ 0.0f, 0.0f, 0.0f };
		glm::vec2 texcoord_0{ 0.0f, 0.0f };
		glm::vec4 tangent{ 0.0f, 0.0f, 0.0f, 0.0f };	/* xyz: tangent, w: bitangent sign (+1/-1), 0 if the mesh has no tangents */
	};

	static inline std::array<VertexInputBindingDesc, 1> bindings
	{
		{
			0,								/* index */
			sizeof(Element),				/* stride */
			VertexInputRate::PER_VERTEX,	/* inputRate */
		}
	};

	static inline std::array<VertexInputAttributeDesc, 4> attributes
	{
		{
			/* POSITION */
			{
				0,												/* bindingIndex */
				0,												/* location */
				offsetof(Element, position),					/* offset */
				Format::R32G32B32_SFLOAT,						/* format */
			},

			/* NORMAL */
			{
				0,
				1,
				offsetof(Element, normal),
				Format::R32G32B32_SFLOAT,
			},

			/* TEXCOORD_0 */
			{
				0,
				2,
				offsetof(Element, texcoord_0),
				Format::R32G32_SFLOAT,
			},

			/* TANGENT */
			{
				0,
				3,
				offsetof(Element, tangent),
				Format::R32G32B32A32_SFLOAT,
			},
		}
	};
};

struct SkinnedMeshVertex
{
	struct Element
	{
		glm::vec3 position{0.0f, 0.0f, 0.0f};
		glm::vec3 normal{0.0f, 0.0f, 0.0f};
		glm::vec2 texcoord{ };
		glm::vec4 weights;			/* start-end joint weights */
		glm::vec4 jointIndices;	/* start-end joint indices */
	};

	static inline std::array<VertexInputBindingDesc, 1> bindings
	{
		{
			0,								/* index */
			sizeof(Element),				/* stride */
			VertexInputRate::PER_VERTEX,	/* inputRate */
		}
	};

	static inline std::array<VertexInputAttributeDesc, 5> attributes
	{
		{
			/* POSITION */
			{
				0,													/* bindingIndex */
				0,													/* location */
				offsetof(Element, position),						/* offset */
				Format::R32G32B32_SFLOAT,							/* format */
			},

			/* NORMAL */
			{
				0,
				1,
				offsetof(Element, normal),
				Format::R32G32B32_SFLOAT,
			},

			/* TEXCOORD */
			{
				0,
				2,
				offsetof(Element, texcoord),
				Format::R32G32_SFLOAT,
			},

			/* Start-End Skinning Weights */
			{
				0,
				3,
				offsetof(Element, weights),
				Format::R32G32B32A32_SFLOAT,
			},

			/* Start-End Joint indices */
			{
				0,
				4,
				offsetof(Element, jointIndices),
				Format::R32G32B32A32_SFLOAT,
			},
		}
	};
};