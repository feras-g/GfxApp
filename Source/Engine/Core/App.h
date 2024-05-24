#pragma once

#include <memory>
#include <Engine/Graphics/GraphicsBackend.h>
#include <Engine/Window/Window.h>

class App
{
protected:
	std::unique_ptr<CommandBuffer> cmdBuffer;
	std::unique_ptr<GraphicsBackend> graphicsBackend;
	std::unique_ptr<Swapchain> swapchain;
	std::unique_ptr<Window> window;
	const char* appName; 
public:
	App() = default;
	virtual ~App() = default;

	/* Events */
	bool bQuit = false;
	bool bInSuspend = false;
	void onSuspend();
	void onResume();

	/* Main application loop */
	void run_main_loop();
	
	bool init(const char* appName);
	bool initGraphicsBackend();
	bool initWindow();

	virtual void update(float dt) = 0;
	virtual void render() = 0;

	void cleanup();

public:
	App(const App&) = delete;
	App(const App&&) = delete;
	App& operator=(const App&) = delete;
	App& operator=(const App&&) = delete;
};
