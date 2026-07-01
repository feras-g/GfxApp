#include "Camera/FirstPersonCameraController.hpp"

#include "UI/UIManager.hpp"

FirstPersonCameraController::FirstPersonCameraController()
{
	m_DebugName = "First Person Camera";
}

void FirstPersonCameraController::Update(float cpuDeltaTimeMS)
{
	CameraControllerBase::Update(cpuDeltaTimeMS);
	m_ForwardVec = glm::normalize(m_Target);
	m_RightVec = glm::normalize(glm::cross(m_ForwardVec, glm::vec3(0.0f, 1.0f, 0.0f)));
	m_UpVec = glm::cross(m_RightVec, m_ForwardVec);

	m_ViewMatrix = glm::lookAt(m_Position, m_Position + m_Target, m_UpVec);

	m_ViewMatrixNeedsUpdate = false;
}

void FirstPersonCameraController::Rotate(float yawAngleRadians, float pitchAngleRadians)
{
	m_Yaw += yawAngleRadians * m_RotationSensitivity;
	m_Pitch -= pitchAngleRadians * m_RotationSensitivity;

	m_Pitch = std::clamp(m_Pitch, -M_PI_OVER_2, M_PI_OVER_2);

	m_Target = glm::normalize(glm::vec3(
		cosf(m_Yaw) * cosf(m_Pitch),
		sinf(m_Pitch),
		cosf(m_Pitch) * sinf(m_Yaw)
	));

	m_ViewMatrixNeedsUpdate = true;
}

void FirstPersonCameraController::Zoom(float offset)
{
	m_ViewMatrixNeedsUpdate = true;
}

