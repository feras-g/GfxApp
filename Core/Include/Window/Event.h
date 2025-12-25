#pragma once

#include <Utils/Singleton.hpp>

class Event : public Singleton<Event>
{
public:
	Event() {};
	void getEvents(bool& quit);
};


