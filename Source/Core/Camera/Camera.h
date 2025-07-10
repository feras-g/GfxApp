#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <Core/Camera/OrbitCameraController.hpp>
#include <Core/Camera/FirstPersonCameraController.hpp>

#include <Core/Graphics/GraphicsResources.hpp>
#include <Core/Graphics/RenderBackends/RenderBackend.h>

class Camera
{
public:
	Camera();
	Camera(float fovDegrees, float aspectRatio, float zNear, float zFar);
	Camera(glm::vec3 pos, glm::vec3 target, glm::vec3 up, float fovDegrees, float aspectRatio, float zNear, float zFar);

	void Update();
	void ShowSettingsUI();
	void SetAspectRatio(float aspectRatio);

	void Translate(glm::vec3 offset, float cpuDeltaTimeMS);
	void Rotate(glm::vec2 mouseClickPos, float cpuDeltaTimeMS);

	void SetBeginRotation(bool value) { m_beginRotation = value; };

	glm::mat4& getView() { return  m_CameraCPUData[RenderBackend::GetCurrentFrameIndex()].view; }
	const glm::mat4& getView() const { return  m_CameraCPUData[RenderBackend::GetCurrentFrameIndex()].view; }
	const glm::mat4& getProjection() const { return  m_CameraCPUData[RenderBackend::GetCurrentFrameIndex()].projection; }

	void UpdateViewMatrix();
	void UpdateProjectionMatrix();

	friend class CameraControllerBase;

	CameraControllerBase constexpr & GetCurrentCameraController() { return *(m_CameraControllers[m_CurrentCameraControllerType].get()); }

protected:
	float m_AspectRatio = 1.0f;
	float m_FovDegrees = 60.0f;
	float m_Znear = 0.01f;
	float m_Zfar = 1000.0f;

	struct CameraCPUData
	{
		glm::mat4 view = glm::identity<glm::mat4>();
		glm::mat4 projection = glm::identity<glm::mat4>();
	};

	std::array<CameraCPUData, RenderBackend::NUM_FRAMES_IN_FLIGHT> m_CameraCPUData;

	bool m_beginRotation = true;
	bool m_beginPan = true;
	bool m_beginZoom = true;

	bool m_ProjectionNeedUpdate = false;

	void InitCameraControllers(glm::vec3 viewPosition, glm::vec3 viewTarget, glm::vec3 viewUpVector);

	enum CameraControllerType
	{
		FPS,
		ORBIT,
		CAMERA_CONTROLLER_COUNT
	};
	
	std::array<std::unique_ptr<CameraControllerBase>, CAMERA_CONTROLLER_COUNT> m_CameraControllers;
	std::array<const char*, CAMERA_CONTROLLER_COUNT> m_CameraControllerNames;
	CameraControllerType m_CurrentCameraControllerType;
};