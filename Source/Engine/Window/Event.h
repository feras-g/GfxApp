#pragma once

#include <Engine/Util/Singleton.hpp>

class Event : public Singleton<Event>
{
public:
	Event() {};
	bool hasEvents(bool& quit);
};


