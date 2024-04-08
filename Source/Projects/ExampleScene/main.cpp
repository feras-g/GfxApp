#include <Engine/Core/BaseSampleApp.h>
#include <Windows.h>
#include <stdio.h>

class ExampleSceneApp : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void tick(float dt) ;
};

void ExampleSceneApp::sampleInit()
{
	printf("Initializing ExampleSceneApp\n");
}

void ExampleSceneApp::tick(float dt)
{
	BaseSampleApp::tick(dt);
	printf("Updating ExampleSceneApp\n");
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    static bool s_in_sizemove = false;
    static bool s_in_suspend = false;
    static bool s_minimized = false;
    static bool s_fullscreen = false;
    // TODO: Set s_fullscreen to true if defaulting to fullscreen.

    switch (message)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        // All painting occurs here, between BeginPaint and EndPaint.
        FillRect(hdc, &ps.rcPaint, (HBRUSH)(COLOR_WINDOW + 1));
        EndPaint(hWnd, &ps);
    }
    return 0;
    }
}

int main()
{
	ExampleSceneApp app;
	app.init("ExampleSceneApp");
	app.run_main_loop();
}
