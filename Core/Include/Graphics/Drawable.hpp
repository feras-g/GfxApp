#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_DRAWABLE_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_DRAWABLE_HPP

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

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_DRAWABLE_HPP
