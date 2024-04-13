#include <Engine/Core/BaseSampleApp.h>

#include <stdio.h>

void BaseSampleApp::init(const char* appName)
{
	App::init(appName);
	sampleInit();
}

void BaseSampleApp::tick(float dt)
{
	//printf("Updating BaseSampleApp\n");
}