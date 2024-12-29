#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <Core/CameraController.h>
#include <Core/Graphics/GraphicsResources.hpp>
#include <Core/Graphics/Components/RenderBackend.h>

class Camera
{
public:
	Camera() = default;
	Camera(glm::vec3 pos, glm::vec3 target, glm::vec3 up, float fovDegrees, float aspectRatio, float zNear, float zFar);

	void init(float fovDegrees, float aspectRatio, float zNear, float zFar);
	void update(bool canUpdate, float deltaTime);
	void displayUI();
	void setAspectRatio(float aspectRatio);

	void rotate(glm::vec2 mouseClickPos);
	void pan(glm::vec2 offset);
	void zoom(glm::vec2 rightMouseClickPos);

	void setIsFirstMouseLeftClick(bool value) { m_isFirstLeftMouseClick = value; };
	void setIsFirstMouseMiddleClick(bool value) { m_isFirstMiddleMouseClick = value; };
	void setIsFirstMouseRightClick(bool value) { m_isFirstRightClickMouse = value; };

	glm::mat4& getView() { return  m_CameraCPUData.view; }
	const glm::mat4& getView() const { return  m_CameraCPUData.view; }
	const glm::mat4& getProjection() const { return  m_CameraCPUData.projection; }

	void setPosition(glm::vec3 position);
	void setTarget(glm::vec3 target);

	void updateView();
	void updateProj();

	friend class ICameraController;

	OrbitCameraController controller;
	float m_zNear = 0.1f;

protected:
	bool m_ProjectionNeedsUpdate = true;
	float m_AspectRatio = 1.0f;
	float m_fovDegrees = 60.0f;
	float m_zFar = 100.0f;

	glm::vec3 m_Position{ 0.0f, 0.0f, 0.0f };
	glm::vec3 m_Target{ 0.0f, 0.0f, -1.0f };
	glm::vec3 m_Up{ 0.0f, 1.0f, 0.0f };

	struct CameraCPUData
	{
		glm::mat4 view = glm::identity<glm::mat4>();
		glm::mat4 projection = glm::identity<glm::mat4>();
	} m_CameraCPUData;

	bool m_isFirstLeftMouseClick = true;
	glm::vec2 m_LastLeftMouseClickPos;

	bool m_isFirstMiddleMouseClick = true;
	glm::vec2 m_LastMiddleMouseClickPos;

	bool m_isFirstRightClickMouse = true;
	glm::vec2 m_LastRightClickMousePos;

	glm::vec2 m_MouseDelta;
};