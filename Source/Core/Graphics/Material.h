#pragma once

#include <Core/Graphics/GraphicsResources.hpp>

struct Material
{
	/* Information read by shaders to retrieve textures */
	int baseColorTexId = 0;
	int metallicRoughnessTexId = -1;
	int roughnessTexId = -1;
	int emissiveTexId = -1;
	int normalTexId = -1;

	//bool doubleSided = false;
	//bool unlit = false;
	//float emissiveColor[3];
	//float emissiveStrength;
};