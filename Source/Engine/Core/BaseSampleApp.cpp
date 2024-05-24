#include <Engine/Core/BaseSampleApp.h>

#include <stdio.h>

void BaseSampleApp::init(const char* appName)
{
	if (App::init(appName))
	{
		sampleInit();
	}
}

void BaseSampleApp::update(float dt)
{
	//printf("Updating BaseSampleApp\n");
}