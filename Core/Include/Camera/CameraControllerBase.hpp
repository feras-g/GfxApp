#ifndef GFXAPP_CORE_INCLUDE_CAMERA_CAMERACONTROLLERBASE_HPP
#define GFXAPP_CORE_INCLUDE_CAMERA_CAMERACONTROLLERBASE_HPP

#include "Utils/MathMacros.hpp"

#include <string>
#include <glm/glm.hpp>

class CameraControllerBase
{
public:
	CameraControllerBase();

	virtual void Update(float cpuDeltaTimeMS = 1.0f);
	virtual void Translate(glm::vec3 offset);
	virtual void Rotate(float yawAngleRadians, float pitchAngleRadians);
	virtual void Zoom(float offset);

	virtual void ShowSettingsUI();

	void SetPosition(glm::vec3 position);
	void SetTarget(glm::vec3 target);
	void SetUpVector(glm::vec3 up);

	glm::vec3 const& GetPosition() const;
	glm::vec3 const& GetTarget() const;
	glm::vec3 const& GetUpVector() const;

	virtual ~CameraControllerBase() = default;

protected:
	friend class Camera;

	bool m_ViewMatrixNeedsUpdate = false;

	float m_TranslationSensitivity;
	float m_RotationSensitivity;
	
	std::string m_DebugName = "Unknown";

	glm::mat4 m_ViewMatrix;

	glm::vec3 m_Position{ 0.0f, 0.0f, 1.0f };
	glm::vec3 m_Target{ 0.0f, 0.0f, 1.0f };

	glm::vec3 m_ForwardVec{ 0.0f, 0.0f, 1.0f };
	glm::vec3 m_RightVec{ 1.0f, 0.0f, 0.0f };
	glm::vec3 m_UpVec{ 0.0f, 1.0f, 0.0f };

	float m_Pitch = 0.0f; // Y - Polar angle - Inclination - [0; PI]
	float m_Yaw = -M_PI_OVER_2; // XZ - Azimuth -  [0; 2*PI]
};

#endif  // GFXAPP_CORE_INCLUDE_CAMERA_CAMERACONTROLLERBASE_HPP
