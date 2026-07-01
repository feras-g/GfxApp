#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_SAMPLER_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_SAMPLER_HPP

#include <Graphics/GraphicsResource.hpp>

/* https://learn.microsoft.com/en-us/windows/uwp/graphics-concepts/texture-filtering */
/* https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkSamplerMipmapMode.html */
enum class TexelFilter
{
	NEAREST = 0,
	LINEAR = 1,
};

/* https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ns-d3d12-d3d12_sampler_desc */
/* https://registry.khronos.org/vulkan/specs/latest/man/html/VkSamplerAddressMode.html */

enum class SamplerAddressMode
{
	REPEAT = 0,	// Aka Wrap for D3D12
	MIRRORED_REPEAT = 1,
	CLAMP_TO_EDGE = 2,
	CLAMP_TO_BORDER = 3,
};

struct SamplerDesc
{
	struct AddressMode // Wrap mode
	{
		/* Specifies the method to use for resolving a U, V, or W texture coordinate that is outside the 0 to 1 range */
		SamplerAddressMode U = SamplerAddressMode::REPEAT;
		SamplerAddressMode V = SamplerAddressMode::REPEAT;
		SamplerAddressMode W = SamplerAddressMode::REPEAT;
	} addressMode;

	struct MinMagMip
	{
		TexelFilter minFilter = TexelFilter::LINEAR;
		TexelFilter magFilter = TexelFilter::LINEAR;
		TexelFilter mipFilter = TexelFilter::LINEAR;
	} filtering;

	bool enableAnisotropy = true;
};

enum class SamplerType
{
	CLAMP_LINEAR = 0,
	CLAMP_NEAREST = 1,
	REPEAT_LINEAR = 2,
	REPEAT_NEAREST = 3,
	COUNT,
	INVALID
};

struct Sampler : GraphicsResource
{
	SamplerDesc desc;
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_SAMPLER_HPP
