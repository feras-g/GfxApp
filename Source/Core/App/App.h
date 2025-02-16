#pragma once

#include <memory>

class RenderBackend;
class Window;

class App
{
protected:
	std::unique_ptr<RenderBackend> pRenderBackend;
	std::unique_ptr<Window> pWindow;
	const char* m_appTitle; 
	double lastCpuFrameTime = 1.0f;
public:
	App() = default;
	virtual ~App() = default;

	bool init(const char* appName);
	bool initGraphicsBackend();
	bool initWindow();

	/* Main application loop */
	void runMainLoop();

	/* Events */
	bool bQuit = false;
	bool bInSuspend = false;
	virtual void onSuspend();
	virtual void onResume();
	virtual void onWindowSizeChanged(uint32_t width, uint32_t height);
	virtual void onMouseMove(uint32_t x, uint32_t y);
	virtual void onLeftMouseButtonDown(uint32_t x, uint32_t y);
	virtual void onMiddleMouseButtonDown(uint32_t x, uint32_t y);
	virtual void onRightMouseButtonDown(uint32_t x, uint32_t y);
	virtual void onMouseWheel(int zDelta);

	/* Derived app specific */
	virtual void update(float dt) = 0;
	virtual void render() = 0;
	virtual void cleanup();

public:
	App(const App&) = delete;
	App(const App&&) = delete;
	App& operator=(const App&) = delete;
	App& operator=(const App&&) = delete;
};
