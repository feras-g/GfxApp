#pragma once

#include <Core/PlatformDefinitions.h>
#include <Core/Graphics/Components/ResourceHandle.h>
#include <unordered_map>
#include <glm/vec2.hpp>
#include <glm/glm.hpp>
#include <ThirdParty/ImGuiColorTextEdit/TextEditor.h>

#include <ThirdParty/ImGuiColorTextEdit/TextEditor.h>
#include <Core/Graphics/Mesh.h>

#include <Core/Camera/Camera.h>
#include <glm/gtc/type_ptr.hpp>
#include <Core/Graphics/Gltf.hpp>

struct CommandBuffer;
struct Texture;
class RenderBackend;

/*
	Base class for projects using an ImGui interface
*/

enum UIWindowFlags
{
	WF_NONE = 0,
	WF_NO_MOVE = 1 << 0,
	WF_NO_RESIZE = 1 << 1,
	WF_ALWAYS_FIT_CONTENT = 1 << 2,
};

class UIManager
{
public:
	static void init(WindowHandle windowHandle, RenderBackend& renderBackend);
	static void beginNewFrame();
	static void render(const CommandBuffer& cmdBuffer);
	static void cleanup();

	static bool beginWindow(const char* name, UIWindowFlags flags = WF_NONE);
	static void endWindow();

	/* 
		Returns the index of the current selected item 
	*/
	static int listBox(const char* name, const char* items[], size_t itemCount);
	
	/* Displays an image */
	static void image(const Texture& texture, const Sampler& sampler, const char* name, int mipLevel = -1);

	/* Returns true if button was clicked */
	static bool button(const char* name);

	static void text(const char* fmt, ...);

	static void textColored(const char* text, float r, float g, float b, float a);
	static void textRed(const char* text) { textColored(text, 1.0f, 0.0f, 0.0f, 1.0f); }
	static void textGreen(const char* text) { textColored(text, 0.0f, 1.0f, 0.0f, 1.0f); }

	static bool inputDragInt(const char* label, int& x, int increment = 1);

	static bool inputFloat(const char* label, float& x);
	static bool inputFloat3(const char* label, float xyz[3]);
	static bool inputFloat4(const char* label, float xyzw[4]);

	static bool inputDragFloat(const char* label, float& x, float increment = 1.0f);
	static bool inputDragFloat3(const char* label, float xyz[3], float increment = 1.0f);
	static bool inputDragFloat4(const char* label, float& x, float& y, float& z, float& w, float increment = 1.0f);

	/* minValue/maxValue : min/max value allowed for each element of the matrix */
	static bool inputDragFloat4x4(const char* label, float mat4x4[16], float increment = 1.0f);

	static bool beginTabBar(const char* title);
	static bool beginTabItem(const char* title);
	static void endTabItem();
	static void endTabBar();

	static bool wantCaptureMouse();
	static bool isWindowHovered();
	static bool isItemHovered();
	static glm::vec2 getItemSize();
	static void separatorText(const char* text);

	static void printColumMajorMat4x4(float mat[16], const char* titleCol1 = "Column 1", const char* titleCol2 = "Column 2", const char* titleCol3 = "Column 3", const char* titleCol4 = "Column 4");

	static void sameLine();

	static glm::vec2 getMousePosInsideItem();

protected:
	// Associates a Texture object with an ImTextureID
	static inline std::unordered_map<ResourceHandle, uint64_t> m_Textures;
	static inline RenderBackend* m_pGraphicsBackend = nullptr;
};

class TextEditorUI
{
public:
	static void render(std::string_view fileToEditPath);
protected:
	static inline TextEditor editor;
	static inline std::string currentEditedFilePath;
};


class UI
{
public:
	/* 
		Render the viewport window, can modify the camera view parameters if
		window size has changed
	*/
	static void showSceneViewport(Camera& camera, const Texture& viewportTexture, const Sampler& sampler);
	static void showGizmo(Camera& camera);
	static void showObjectInspector(const GLTFScene& scene);
	static void showGltfSceneTree(const GLTFScene& scene);
	static void showRenderStatistics(std::span<std::pair<const char*, double>> labeledStatistic);

	/* Mouse position inside the viewport window */
	static inline glm::vec2 viewportMousePos;

	/* Viewport window dimensions, corresponding to the displayed texture dimensions */
	static inline glm::vec2 viewportSize;
	static inline float viewportAspectRatio = 1.0f;

	static constexpr bool isMouseOverViewport() { return m_IsMouseOverViewport; };
	static constexpr bool canMousePick() { return m_CanMousePick; };
	static constexpr bool isMouseOverGizmo() { return m_isMouseOverGizmo; };

	static inline GltfMesh* pSelectedMesh = nullptr;
	static inline AABB* pSelectedAABB = nullptr;
protected:
	static inline bool m_CanMousePick = false;
	static inline bool m_IsMouseOverViewport = false;
	static inline bool m_isMouseOverGizmo = false;
};