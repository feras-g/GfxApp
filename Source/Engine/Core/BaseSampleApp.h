#pragma once

#include <Engine/CommonIncludes.h>
#include <Engine/Graphics/Components/RenderBackend.h>
#include <Engine/Window/Window.h>
#include <Engine/Util/Logger.h>

/* 
	Base class handling the boilerplate init/update of functionalities usually common to sample apps 
	(i.e default window initialization, camera movement updates ...)
*/

class BaseSampleApp : public App
{
public:
	void init(const char* appName);
	void update(float dt) override;
	virtual void sampleInit() = 0;
};