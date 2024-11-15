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

struct Vertex_PosNormalTexCoord
{
	/* Pos + Normal + Texcoord */
	struct Element
	{
		glm::vec4 position{ 0.0f, 0.0f, 0.0f, 1.0f };
		glm::vec4 normal{ 0.0f, 0.0f, 0.0f, 0.0f };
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
				0,													/* bindingIndex */
				0,													/* location */
				0,													/* offset */
				Format::R32G32B32A32_SFLOAT,						/* format */
			},

			/* Normal */
			{
				0,
				1,
				GetFormatSizeInBytes(Format::R32G32B32A32_SFLOAT),
				Format::R32G32B32A32_SFLOAT,
			},

			/* TexCoord */
			{
				0,
				2,
				GetFormatSizeInBytes(Format::R32G32B32A32_SFLOAT) + GetFormatSizeInBytes(Format::R32G32B32A32_SFLOAT),
				Format::R32G32_SFLOAT,
			}
		}
	};
};