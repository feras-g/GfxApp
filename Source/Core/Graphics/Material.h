#pragma once

#include <Core/Graphics/GraphicsResources.hpp>

// https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#reference-material-pbrmetallicroughness
struct Material
{
	/* Information read by shaders to retrieve textures */
	int baseColorTexId = 0;
	int metallicRoughnessTexId = -1;
	int roughnessTexId = -1;
	int emissiveTexId = -1;
	// -- 16 bytes
	float emissiveFactor[3]{ 0.0f, 0.0f,0.0f };	// https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#_material_emissivefactor
	int normalTexId = -1;
	// -- 16 bytes
	float baseColorFactor[4]{ 1.0f, 1.0f, 1.0f, 1.0f };

	//bool doubleSided = false;
	//bool unlit = false;
	//float emissiveColor[3];
	//float emissiveStrength;
};