#ifndef GFXAPP_CORE_INCLUDE_CAMERA_CAMERA_HPP
#define GFXAPP_CORE_INCLUDE_CAMERA_CAMERA_HPP

#include <array>
#include <memory>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <Camera/OrbitCameraController.hpp>
#include <Camera/FirstPersonCameraController.hpp>
#include <Graphics/RenderBackend/RenderBackendConstants.hpp>

class Camera
{
public:
	Camera();
	Camera(float fovDegrees, float aspectRatio, float zNear, float zFar);
	Camera(glm::vec3 pos, glm::vec3 target, glm::vec3 up, float fovDegrees, float aspectRatio, float zNear, float zFar);

	void Update(float cpuDeltaTimeMS);
	void ShowSettingsUI();
	void SetAspectRatio(float aspectRatio);

	glm::mat4& getView();
	const glm::mat4& getView() const;
	const glm::mat4& getProjection() const;

	void Translate(glm::vec3 offset, float cpuDeltaTimeMS);
	void Rotate(glm::vec2 mouseClickPos, float cpuDeltaTimeMS);

	void SetBeginRotation(bool value) { m_beginRotation = value; };

	void UpdateViewMatrix();
	void UpdateProjectionMatrix();

	friend class CameraControllerBase;

	CameraControllerBase & GetCurrentCameraController() { return *(m_CameraControllers[m_CurrentCameraControllerType].get()); }
	CameraControllerBase const & GetCurrentCameraController() const { return *(m_CameraControllers[m_CurrentCameraControllerType].get()); }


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

	std::array<CameraCPUData, NUM_FRAMES_IN_FLIGHT> m_CameraCPUData;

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

#endif  // GFXAPP_CORE_INCLUDE_CAMERA_CAMERA_HPP
