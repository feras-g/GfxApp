#pragma once

#include <unordered_map>
#include <memory>
#include <span>

#include <glm/vec2.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <Core/Graphics/ResourceManager/ResourceHandle.hpp>
#include <Core/Window/Window.h>

#include <ThirdParty/ImGuiColorTextEdit/TextEditor.h>

#include <Core/Util/Timer.h>

struct CommandBuffer;
struct Texture;
struct AABB;
struct Sampler;
class Camera;
class RenderBackend;
class SceneNode;
class LightingManager;
class Scene;
struct LightComponent;
struct MeshComponent;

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
	static void Init(WindowHandle windowHandle, RenderBackend& renderBackend);
	static void BeginNewFrame();
	static void Render(const CommandBuffer& cmdBuffer);
	static void Cleanup();

	static bool BeginWindow(const char* name, UIWindowFlags flags = WF_NONE);
	static void EndWindow();

	/* 
		Returns the index of the current selected item 
	*/
	static int ListBox(const char* name, const char* items[], size_t itemCount);
	
	/* Displays an image */
	static void Image(const Texture& texture, const Sampler& sampler, const char* name, int mipLevel = -1);

	/* Returns true if button was clicked */
	static bool Button(const char* name);

	static bool InputDragInt(const char* label, int& x, float vspeed = 1.0f);

	static bool InputFloat(const char* label, float& x);
	static bool InputFloat3(const char* label, float xyz[3]);
	static bool InputFloat4(const char* label, float xyzw[4]);

	static bool InputDragFloat(const char* label, float& x, float vspeed = 1.0f, float vmin = 0.0f);
	static bool InputDragFloat3(const char* label, float xyz[3], float vspeed = 1.0f, float vmin = 0.0f);
	static bool InputDragFloat4(const char* label, float xyzw[3], float vspeed = 1.0f, float vmin = 0.0f);

	static bool InputColorEdit3(const char* label, float xyz[3]);

	/* minValue/maxValue : min/max value allowed for each element of the matrix */
	static bool InputDragFloat4x4(const char* label, float mat4x4[16], float increment = 1.0f);

	static bool BeginTabBar(const char* title);
	static bool BeginTabItem(const char* title);
	static void EndTabItem();
	static void EndTabBar();

	static bool WantCaptureMouse();
	static bool IsWindowHovered();
	static bool IsItemHovered();
	static glm::vec2 GetItemSize();
	static void SeparatorText(const char* text);

	static void PrintColumMajorMat4x4(float const mat[16], const char* titleCol1 = "Column 1", const char* titleCol2 = "Column 2", const char* titleCol3 = "Column 3", const char* titleCol4 = "Column 4");

	static void SameLine();

	static glm::vec2 GetMousePosInsideItem();

	static bool WantCapture();

protected:
	// Associates a Texture object with an ImTextureID
	static inline std::unordered_map<ResourceHandle, uint64_t> m_Textures;
	static inline RenderBackend* m_pRenderBackend = nullptr;
};

class TextEditorUI
{
public:
	void Render(std::string_view fileToEditPath);
protected:
	TextEditor editor;
	std::string currentEditedFilePath;
};

class UI
{
public:
	static void ShowMainMenuBar();
	static void ShowGizmo(Camera& camera);
	static void ShowScenePanel(Scene& scene);
	static void ShowRenderStatistics(std::span<std::pair<const char*, double>> labeledStatistic);
	static void ShowNodeEditPanel(std::shared_ptr<SceneNode>& node);

	static void ShowShaderEditor();

	static void ShowTimeSamplesPlot(std::span<TimerStats> timerStats);

	/* Mouse position inside the viewport window */
	static inline glm::vec2 viewportMousePos;

	/* Viewport window dimensions, corresponding to the displayed texture dimensions */
	static inline glm::vec2 viewportSize;

	static inline std::shared_ptr<SceneNode> pSelectedNode = nullptr;
	static inline AABB* pSelectedAABB = nullptr;

	friend class UIManager;
private:
	static void ShowNodeComponentsEdit(std::shared_ptr<SceneNode>& node);
	static void RenderTreeNode(std::shared_ptr<SceneNode>& currentNode);
	static void ShowLightComponentEdit(LightComponent* lightNode);
	static void ShowMeshComponentEdit(MeshComponent* meshComponent);

	static inline TextEditorUI m_ShaderEditor;
	static inline RenderBackend* m_pRenderBackend = nullptr;
};