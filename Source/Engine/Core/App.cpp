#include <Engine/Core/App.h>
#include <Engine/Util/Timer.h>

void App::run_main_loop()
{
	while(!quit)
    {
        update(1.0f);
        /* render */
    }
}

void App::init()
{
    /* initializes basic systems used by the derived applications i.e window, inputs, timer ... */
}

void App::exit()
{

}
