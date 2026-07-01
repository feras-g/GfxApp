#ifndef GFXAPP_CORE_INCLUDE_ENGINE_ENGINE_HPP
#define GFXAPP_CORE_INCLUDE_ENGINE_ENGINE_HPP

#include <memory>

class RenderBackend;
class Window;
class App;

class Engine
{
public:
	void init(const char* title, App* pUserData);
	bool initWindow(const char* title, App* pUserData);
	bool initGraphicsBackend();

	RenderBackend& GetRenderBackendRef();
	Window& GetWindowRef();

protected:
	std::unique_ptr<RenderBackend> m_pRenderBackend;
	std::unique_ptr<Window> m_pWindow;
};

#endif  // GFXAPP_CORE_INCLUDE_ENGINE_ENGINE_HPP
