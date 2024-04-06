#pragma once

#include <Engine/Common.h>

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