#pragma once

#include <Engine/Common.h>
#include <Engine/Core/BaseSampleApp.h>

/*
	Base class for projects using an ImGui interface
*/

class BaseImGuiApp : public BaseSampleApp
{
public:
	virtual void sampleInit() final override;
};