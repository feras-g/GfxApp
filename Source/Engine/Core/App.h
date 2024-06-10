#pragma once

#include <memory>
#include <Engine/Graphics/GraphicsBackend.h>
#include <Engine/Window/Window.h>

class App
{
protected:
	std::unique_ptr<GraphicsBackend> graphicsBackend;
	std::unique_ptr<Window> window;
	const char* m_appTitle; 
public:
	App() = default;
	virtual ~App() = default;

	/* Events */
	bool bQuit = false;
	bool bInSuspend = false;
	void onSuspend();
	void onResume();
	void onWindowSizeChanged(uint32_t width, uint32_t height);

	/* Main application loop */
	void runMainLoop();
	
	bool init(const char* appName);
	bool initGraphicsBackend();
	bool initWindow();

	virtual void update(float dt) = 0;
	virtual void render() = 0;

	virtual void cleanup();

public:
	App(const App&) = delete;
	App(const App&&) = delete;
	App& operator=(const App&) = delete;
	App& operator=(const App&&) = delete;
};
