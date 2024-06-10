#pragma once

#include <Engine/Common.h>

/*
	Base class for projects using an ImGui interface
*/

class EngineImGui
{
public:
	static void init(WindowHandle windowHandle, GraphicsBackend* graphicsBackend);
	static void update(float dt);
	static void render(const CommandBuffer& cmdBuffer);
	static void cleanup();
};