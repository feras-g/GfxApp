#pragma once

#include <Core/Graphics/GraphicsResources.hpp>

struct Material
{
	/* Information read by shaders to retrieve textures */
	int16_t baseColorTexId = -1;
	int16_t metallicRoughnessTexId = -1;
	int16_t roughnessTexId = -1;
	int16_t emissiveTexId = -1;
	int16_t normalTexId = -1;

	//bool doubleSided = false;
	//bool unlit = false;
	//float emissiveColor[3];
	//float emissiveStrength;
};