#pragma once

#include <memory>

#include <Core/Engine.h>

class RenderBackend;
class Window;

class App
{
protected:
	const char* m_appTitle = "Unknown App";

	/* Time elapsed between start of previous frame and start of current frame */
	float m_DeltaTimeMs = 1.0f;
	float m_LastFrameStart = 0.0f;

	float m_TimeMs = 1.0f;
	std::unique_ptr<Engine> m_pEngine;
public:
	App() = default;
	virtual ~App() = default;

	bool Init(const char* appName);

	/* Main application loop */
	void Run();

	/* Events */
	bool bQuit = false;
	bool bIsSuspended = false;
	virtual void OnSuspend();
	virtual void OnResume();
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
