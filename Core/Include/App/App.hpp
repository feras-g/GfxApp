#ifndef GFXAPP_CORE_INCLUDE_APP_APP_HPP
#define GFXAPP_CORE_INCLUDE_APP_APP_HPP

#include <memory>

#include <Engine/Engine.hpp>

class RenderBackend;
class Window;

class App
{
protected:
	const char* m_appTitle = "Unknown App";

	/* Time elapsed in milliseconds between the start of the previous frame and the start of the current frame */
	float m_DeltaTimeMs = 1.0f;
	float m_LastFrameStart = 0.0f;

	float m_TimeMs = 1.0f;
	std::unique_ptr<Engine> m_pEngine;
public:
	App() = default;
	virtual ~App() = default;

	virtual bool Init(const char* appName);
	virtual void Update(float deltaTimeMs, float timeMs) = 0;
	virtual void Render() = 0;
	virtual void Cleanup();

	void Run();

	/* Events */
	bool bQuit = false;
	bool bIsSuspended = false;
	virtual void OnSuspend();
	virtual void OnResume();
	virtual void OnWindowResize(uint32_t width, uint32_t height);
	virtual void OnMouseMove(uint32_t x, uint32_t y) = 0;
	virtual void OnLeftMouseButtonDown(uint32_t x, uint32_t y) = 0;
	virtual void OnMiddleMouseButtonDown(uint32_t x, uint32_t y) = 0;
	virtual void OnRightMouseButtonDown(uint32_t x, uint32_t y) = 0;
	virtual void OnMouseWheel(int zDelta) = 0;



public:
	App(const App&) = delete;
	App(const App&&) = delete;
	App& operator=(const App&) = delete;
	App& operator=(const App&&) = delete;
};

#endif  // GFXAPP_CORE_INCLUDE_APP_APP_HPP
