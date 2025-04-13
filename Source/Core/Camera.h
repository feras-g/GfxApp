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
	void update(float deltaTime);
	void uiEditorMenu();
	void setAspectRatio(float aspectRatio);

	void rotate(glm::vec2 mouseClickPos);
	void pan(glm::vec2 offset);
	void zoom(glm::vec2 rightMouseClickPos);

	void setBeginPan(bool value) { m_beginPan = value; };
	void setBeginRotation(bool value) { m_beginRotation = value; };
	void setBeginZoom(bool value) { m_beginZoom = value; };

	glm::mat4& getView() { return  m_CameraCPUData.view; }
	const glm::mat4& getView() const { return  m_CameraCPUData.view; }
	const glm::mat4& getProjection() const { return  m_CameraCPUData.projection; }

	void setPosition(glm::vec3 position);
	void setTarget(glm::vec3 target);
	void setUpVector(glm::vec3 up);

	void updateView();
	void updateProj();

	friend class ICameraController;

	OrbitCameraController controller;
	float zNear = 0.1f;

	bool hasUpdatedCameraInEditor() { return m_hasUpdatedCameraInEditorMenu; }

protected:
	float m_AspectRatio = 1.0f;
	float m_fovDegrees = 60.0f;
	float m_zFar = 100.0f;

	struct CameraCPUData
	{
		glm::mat4 view = glm::identity<glm::mat4>();
		glm::mat4 projection = glm::identity<glm::mat4>();
	} m_CameraCPUData;


	bool m_beginRotation = true;
	bool m_beginPan = true;
	bool m_beginZoom = true;

	bool m_hasUpdatedCameraInEditorMenu = false;
};