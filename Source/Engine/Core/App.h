#pragma once

#include <cstdint>

class App
{
public:
	App(const char* title, uint32_t width, uint32_t height);
	virtual ~App();

	virtual void init() = 0;
	virtual void update(float t, float dt) = 0;
	virtual void render() = 0;
	virtual void exit() = 0;

    /* Main application loop */
	void run();

public:
	App() = delete;
	App(const App&) = delete;
	App(const App&&) = delete;
	App& operator=(const App&) = delete;
	App& operator=(const App&&) = delete;
};
