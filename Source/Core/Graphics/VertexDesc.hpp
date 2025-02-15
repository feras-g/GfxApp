#pragma once

#include <Core/Graphics/GraphicsEnums.hpp>
#include <Core/Graphics/GraphicsPipelineStates.hpp>

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

struct Vertex_PosOnly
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

struct StaticMeshVertex_PosNormalTexCoord
{
	/* Pos + Normal + Texcoord */
	struct Element
	{
		glm::vec3 position{ 0.0f, 0.0f, 0.0f};
		glm::vec3 normal{ 0.0f, 0.0f, 0.0f };
		glm::vec2 texcoord{ 0.0f, 0.0f };
	};

	static inline std::array<VertexInputBindingDesc, 1> bindings
	{
		{
			0,								/* index */
			sizeof(Element),		/* stride */
			VertexInputRate::PER_VERTEX,	/* inputRate */
		}
	};

	static inline std::array<VertexInputAttributeDesc, 3> attributes
	{
		{
			/* Position */
			{
				0,												/* bindingIndex */
				0,												/* location */
				offsetof(Element, position),					/* offset */
				Format::R32G32B32_SFLOAT,						/* format */
			},

			/* Normal */
			{
				0,
				1,
				offsetof(Element, normal),
				Format::R32G32B32_SFLOAT,
			},

			/* TexCoord */
			{
				0,
				2,
				offsetof(Element, texcoord),
				Format::R32G32_SFLOAT,
			}
		}
	};
};

struct SkinnedMeshVertex_PosNormalTexCoord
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
			/* Position */
			{
				0,													/* bindingIndex */
				0,													/* location */
				offsetof(Element, position),						/* offset */
				Format::R32G32B32_SFLOAT,							/* format */
			},

			/* Normal */
			{
				0,
				1,
				offsetof(Element, normal),
				Format::R32G32B32_SFLOAT,
			},

			/* TexCoord */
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