#include <Engine/Core/App.h>
#include <Engine/Util/Timer.h>

void App::run()
{
	bool quit = false;
	while(!quit)
    {
        update(0.0f, 0.0f);
        render();
    }
}