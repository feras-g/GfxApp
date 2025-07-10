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
	float m_LastFrameCpuTimeMs = 1.0f;
	float m_TimeMs = 1.0f;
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
	virtual void OnWindowSizeChanged(uint32_t width, uint32_t height);
	virtual void OnMouseMove(uint32_t x, uint32_t y) = 0;
	virtual void OnLeftMouseButtonDown(uint32_t x, uint32_t y) = 0;
	virtual void OnMiddleMouseButtonDown(uint32_t x, uint32_t y) = 0;
	virtual void OnRightMouseButtonDown(uint32_t x, uint32_t y) = 0;
	virtual void OnMouseWheel(int zDelta) = 0;

	/* Derived app specific */
	virtual void Update(float deltaTimeMs, float timeMs);
	virtual void Render() = 0;
	virtual void Cleanup();

public:
	App(const App&) = delete;
	App(const App&&) = delete;
	App& operator=(const App&) = delete;
	App& operator=(const App&&) = delete;
};
