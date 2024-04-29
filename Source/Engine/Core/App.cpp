#include <Engine/Core/App.h>
#include <Engine/Util/Timer.h>
#include <Engine/Util/Assert.hpp>
#ifdef _WIN32
#include <Engine/Window/Win32Window.h>
#endif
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
    this->appName = appName;


    /* Graphics Backend */
#ifdef ENGINE_CONFIG_VULKAN
    graphicsBackend = std::make_unique<GraphicsBackendVulkan>();
#endif // ENGINE_CONFIG_VULKAN

    if (graphicsBackend->init() == false)
    {
        printf("Failed to initialize Graphics Backend. Quitting\n");
        return false;
    }

    /* Window */
#ifdef _WIN32
    window = std::make_unique<Win32Window>();
#endif // ENGINE_CONFIG_VULKAN

    initWindow();

    return true;
}

bool App::initWindow()
{
    WindowInfo windowInfo
    {
        .width = 1920,
        .height = 1080,
        .title = appName,
        .user_data = this
    };

    ENGINE_ASSERT(window->init(windowInfo));

    swapchain = std::make_unique<Swapchain>();
    swapchain->width = windowInfo.width;
    swapchain->height = windowInfo.height;
    swapchain->format = Format::R8G8B8A8_UNORM;

    ENGINE_ASSERT(graphicsBackend->createSwapchain(swapchain.get(), window->getHandle()));

    return true;
}

void App::exit()
{

}
