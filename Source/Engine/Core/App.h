#pragma once

#include <cstdint>

class App
{
public:
	App() = default;
	virtual ~App() = default;

	/* Main application loop */
	bool quit = false;
	void run_main_loop();
	
	void init(const char* appName);
	virtual void update(float dt) = 0;
	void exit();

public:
	App(const App&) = delete;
	App(const App&&) = delete;
	App& operator=(const App&) = delete;
	App& operator=(const App&&) = delete;
};
