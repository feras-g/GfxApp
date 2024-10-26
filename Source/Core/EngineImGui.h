#pragma once

#include <Core/PlatformDefinitions.h>
#include <Core/Graphics/Components/ResourceHandle.h>
#include <unordered_map>
#include <glm/vec2.hpp>

struct CommandBuffer;
struct Texture;
class RenderBackend;
typedef void* ImTextureID;

/*
	Base class for projects using an ImGui interface
*/

enum UIWindowFlags
{
	WF_NONE = 0,
	WF_NO_MOVE = 1 << 0,
	WF_NO_RESIZE = 1 << 1
};

class EngineImGui
{
public:
	static void init(WindowHandle windowHandle, RenderBackend* pGraphicsBackend);
	static void update(float dt);
	static void render(const CommandBuffer& cmdBuffer);
	static void cleanup();

	static void beginWindow(const char* name, UIWindowFlags flags = WF_NONE);
	static void endWindow();

	/* 
		Returns the index of the current selected item 
	*/
	static int listBox(const char* name, const char* items[], size_t itemCount);
	
	/* Displays an image */
	static void image(const Texture& texture, const char* name);

	/* Returns true if button was clicked */
	static bool button(const char* name);

	static void text(const char* fmt, ...);

	static void textColored(const char* text, float r, float g, float b, float a);
	static void textRed(const char* text) { textColored(text, 1.0f, 0.0f, 0.0f, 1.0f); }
	static void textGreen(const char* text) { textColored(text, 0.0f, 1.0f, 0.0f, 1.0f); }

	static bool inputDragVec3(const char* label, float xyz[3], float increment = 1.0f);
	static bool inputDragFloat(const char* label, float& x, float increment = 1.0f);

	static bool inputVec4(const char* label, float xyzw[4]);
	static bool inputDragVec4(const char* label, float& x, float& y, float& z, float& w, float increment = 1.0f);

	/* minValue/maxValue : min/max value allowed for each element of the matrix */
	static bool inputDragMat4x4(const char* label, float mat4x4[16], float increment = 1.0f);

	static bool wantCaptureMouse();
	static bool isWindowHovered();
	static bool isItemHovered();
	static glm::vec2 getWindowSize();

protected:
	// Associates a Texture object with an ImTextureID
	static inline std::unordered_map<ResourceHandle, ImTextureID> m_Textures;
	static inline RenderBackend* m_pGraphicsBackend = nullptr;
	
	/* Sets global config */
	static void setIOConfig();
};