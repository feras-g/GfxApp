#pragma once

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

	RenderBackend& getRenderBackendRef();
	Window& getWindowRef();

protected:
	std::unique_ptr<RenderBackend> m_pRenderBackend;
	std::unique_ptr<Window> m_pWindow;
};
