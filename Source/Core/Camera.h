#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <Core/CameraController.h>
#include <Core/Graphics/GraphicsResources.hpp>

class RenderBackend;

class Camera
{
public:
	Camera() = default;
	Camera(glm::vec3 pos, glm::vec3 target, glm::vec3 up, float fovDegrees, float aspectRatio, float zNear, float zFar);

	void init(float fovDegrees, float aspectRatio, float zNear, float zFar);
	void update(float deltaTime);
	void displayUI();
	void setAspectRatio(float aspectRatio);
	void createGPUBuffer(RenderBackend* pRenderBackend);

	void rotate(glm::vec2 mouseClickPos);
	void pan(glm::vec2 offset);
	void zoom(glm::vec2 rightMouseClickPos);

	void setIsFirstMouseLeftClick(bool value) { m_isFirstLeftClickMouse = value; };
	void setIsFirstMouseMiddleClick(bool value) { m_isFirstMiddleClickMouse = value; };
	void setIsFirstMouseRightClick(bool value) { m_isFirstRightClickMouse = value; };

	const glm::mat4& getView() { return shaderInfo.view; }
	const glm::mat4& getProjection() { return shaderInfo.projection; }

	friend class ICameraController;

	OrbitCameraController controller;

	Buffer ubo;

protected:
	bool m_ProjectionNeedsUpdate = true;
	float m_AspectRatio = 1.0f;
	float m_fovDegrees = 60.0f;
	float m_zNear = 0.01f;
	float m_zFar = 100.0f;

	glm::vec3 m_Pos{ 0.0f, 0.0f, 0.0f };
	glm::vec3 m_Target{ 0.0f, 0.0f, -1.0f };
	glm::vec3 m_Up{ 0.0f, 1.0f, 0.0f };

	struct ShaderInfo
	{
		glm::mat4 view = glm::identity<glm::mat4>();
		glm::mat4 projection = glm::identity<glm::mat4>();
	} shaderInfo;


	bool m_isFirstLeftClickMouse = true;
	glm::vec2 m_LastLeftClickMousePos;

	bool m_isFirstMiddleClickMouse = true;
	glm::vec2 m_LastMiddleClickMousePos;

	bool m_isFirstRightClickMouse = true;
	glm::vec2 m_LastRightClickMousePos;

	glm::vec2 m_MouseDelta;
};