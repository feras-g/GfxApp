#pragma once

#include <Engine/Util/Singleton.hpp>

#include <glm/vec2.hpp>

class Event : public Singleton<Event>
{
public:
	Event() {};
	bool hasEvents(bool& quit);
	
	glm::ivec2 mousePosClient;
};


