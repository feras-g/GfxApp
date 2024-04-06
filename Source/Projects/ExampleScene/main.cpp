#include <Engine/Core/BaseSampleApp.h>

#include <stdio.h>

class ExampleSceneApp : public BaseSampleApp
{
public:
	void sampleInit() final override;
	void update(float dt) ;
};

void ExampleSceneApp::sampleInit()
{
	printf("Initializing ExampleSceneApp\n");
}

void ExampleSceneApp::update(float dt)
{
	BaseSampleApp::update(dt);
	printf("Updating ExampleSceneApp\n");
}

int main()
{
	ExampleSceneApp app;
	app.init("ExampleSceneApp");
	app.run_main_loop();
}
