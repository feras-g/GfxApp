#pragma once

class Mesh;
class Material;

struct Drawable
{
	Mesh* mesh = nullptr;
	Material* material = nullptr;

	float position[3];
	float rotation[3];
	float scale[3];
};