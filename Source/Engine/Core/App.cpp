#include <Engine/Core/App.h>
#include <Engine/Util/Timer.h>
#include <Engine/Window/Window.h>
#include <Engine/Window/Input.h>

void App::run_main_loop()
{
	while(!quit)
    {
        Input::getInstance().handleEvents();
        update(1.0f);
        /* render */
    }
}

void App::init(const char* appName)
{
    printf("Initializing App \"%s\"", appName);
    /* initializes basic systems used by the derived applications i.e window, inputs, timer ... */
    WindowInfo windowInfo
    {
        .width = 1920,
        .height = 1080,
        .title = appName
    };
    Window::getInstance().init(windowInfo);
}

void App::exit()
{

}
