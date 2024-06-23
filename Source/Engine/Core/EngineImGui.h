#pragma once

#include <Engine/Window/Window.h>

struct CommandBuffer;
class RenderBackend;

/*
	Base class for projects using an ImGui interface
*/

class EngineImGui
{
public:
	static void init(WindowHandle windowHandle, RenderBackend* graphicsBackend);
	static void update(float dt);
	static void render(const CommandBuffer& cmdBuffer);
	static void cleanup();
};