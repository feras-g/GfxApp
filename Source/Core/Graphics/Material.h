#pragma once

#include <Core/Graphics/GraphicsResources.hpp>

struct MaterialTextureIds
{
	uint16_t baseColorTexId;
	uint16_t metallicRoughnessTexId;
	uint16_t roughnessTexId;
	uint16_t emissiveTexId;
	uint16_t normalTexId;
};

struct Material
{
	/* Information read by shaders to retrieve textures */
	MaterialTextureIds textureIds;
	bool doubleSided = false;
	bool unlit = false;
	float emissiveColor[3];
	float emissiveStrength;
};