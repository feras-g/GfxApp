#pragma once

/*
	Provides a common interface for arbitrary graphics API resources (textures, shaders...)
*/

struct IGraphicsApiResourceWrapper
{
	virtual void destroy() = 0;
	/* Used by Resource managers to check if resource is valid */
	uint16_t magicNumber = 0xFFFF;
};
