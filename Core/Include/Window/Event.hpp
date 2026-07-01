#ifndef GFXAPP_CORE_INCLUDE_WINDOW_EVENT_HPP
#define GFXAPP_CORE_INCLUDE_WINDOW_EVENT_HPP

#include <Utils/Singleton.hpp>

class Event : public Singleton<Event>
{
public:
	Event() {};
	void getEvents(bool& quit);
};



#endif  // GFXAPP_CORE_INCLUDE_WINDOW_EVENT_HPP
