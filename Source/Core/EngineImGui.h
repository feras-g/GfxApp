#pragma once

#include <Core/PlatformDefinitions.h>
#include <Core/Graphics/Components/ResourceHandle.h>
#include <unordered_map>

struct CommandBuffer;
struct Texture;
class RenderBackend;
typedef void* ImTextureID;

/*
	Base class for projects using an ImGui interface
*/

class EngineImGui
{
public:
	static void init(WindowHandle windowHandle, RenderBackend* pGraphicsBackend);
	static void update(float dt);
	static void render(const CommandBuffer& cmdBuffer);
	static void cleanup();

	static void beginWindow(const char* name);
	static void endWindow();

	/* 
		Returns the index of the current selected item 
	*/
	static int listBox(const char* name, const char* items[], size_t itemCount);

	/* Displays an image */
	static void image(const Texture& texture, const char* name);

	/* Returns true if button was clicked */
	static bool button(const char* name);

	static void text(const char* content, float r, float g, float b, float a);
	static void textRed(const char* content) { text(content, 1.0f, 0.0f, 0.0f, 1.0f); }
	static void textGreen(const char* content) { text(content, 0.0f, 1.0f, 0.0f, 1.0f); }

protected:
	// Associates a Texture object with an ImTextureID
	static inline std::unordered_map<ResourceHandle, ImTextureID> m_Textures;
	static inline RenderBackend* m_pGraphicsBackend = nullptr;
};