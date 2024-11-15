#pragma once

#include <Core/Util/Singleton.hpp>

class Event : public Singleton<Event>
{
public:
	Event() {};
	void getEvents(bool& quit);
};


