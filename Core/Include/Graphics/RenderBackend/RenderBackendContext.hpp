#ifndef RENDER_BACKEND_CONTEXT_HPP
#define RENDER_BACKEND_CONTEXT_HPP

/*
* Holds the common objects related to a graphics API context
* i.e device, physical device, instance and queue objects
*/

class RenderBackendContext
{
public:
	virtual ~RenderBackendContext() = default;
};

#endif // !RENDER_BACKEND_CONTEXT_HPP
