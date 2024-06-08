#include <Engine/Core/BaseImGuiApp.h>

#ifdef _WIN32
#include <ThirdParty/imgui/backends/imgui_impl_win32.h>
#endif // _WIN32

void BaseImGuiApp::sampleInit()
{
#ifdef _WIN32
	ImGui_ImplWin32_Init(App::window->getHandle());
#endif // _WIN32
}