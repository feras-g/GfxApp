#pragma once

#include <Engine/Util/Singleton.hpp>

#include <glm/vec2.hpp>

class Event : public Singleton<Event>
{
public:
	Event() {};
	void poll();
	// https://learn.microsoft.com/en-us/windows/win32/learnwin32/what-is-a-window-#screen-and-window-coordinates
	glm::ivec2 mousePosClient;
};


