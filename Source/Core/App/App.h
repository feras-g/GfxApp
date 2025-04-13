#pragma once

#include <memory>

#include <Core/Engine.h>

class RenderBackend;
class Window;

class App
{
protected:
	const char* m_appTitle = "Unknown App";

	/* Last CPU frame time in milliseconds */
	double lastFrameTimeMs = 1.0f;
	std::unique_ptr<Engine> m_pEngine;
public:
	App() = default;
	virtual ~App() = default;

	bool init(const char* appName);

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
	virtual void update(float deltaTimeMs, float timeMs) = 0;
	virtual void render() = 0;
	virtual void cleanup();

public:
	App(const App&) = delete;
	App(const App&&) = delete;
	App& operator=(const App&) = delete;
	App& operator=(const App&&) = delete;
};
