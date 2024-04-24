#include <Engine/Core/App.h>
#include <Engine/Util/Timer.h>
#include <Engine/Util/Assert.hpp>
#include <Engine/Window/Window.h>
#include <Engine/Window/Event.h>

#include <Engine/Graphics/GraphicsBackendVulkan.h>

void App::run_main_loop()
{
	while(!quit)
    {
        if (!Event::getInstance().hasEvents(quit))
        {
            tick(1.0f);
        }
        /* render */
    }
}

bool App::init(const char* appName)
{
    printf("Initializing App \"%s\"\n", appName);
    /* initializes basic systems used by the derived applications i.e window, inputs, timer ... */
    WindowInfo windowInfo
    {
        .width = 1920,
        .height = 1080,
        .title = appName,
        .user_data = this
    };

    if (Window::getInstance().init(windowInfo) == false)
    {
        return false;
    }

    /* Graphics Backend */
#ifdef ENGINE_CONFIG_VULKAN
    graphicsBackend = std::make_unique<GraphicsBackendVulkan>();
#endif // ENGINE_CONFIG_VULKAN

    if (graphicsBackend->init() == false)
    {
        printf("Failed to initialize Graphics Backend. Quitting\n");
        return false;
    }

    return true;
}

void App::exit()
{

}
