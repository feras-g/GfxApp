#pragma once

#include <Engine/Common.h>
#include <Engine/Core/BaseSampleApp.h>

/*
	Base class for projects using an ImGui interface
*/

class BaseImGuiApp : public BaseSampleApp
{
public:
	void init(const char* appName);
	void update(float dt) override;
	virtual void sampleInit() = 0;
	void initImGui();
	void renderImGui(const CommandBuffer& cmdBuffer);
	virtual void cleanup() override;
};