#include "Camera/OrbitCameraController.hpp"

#include "UI/UIManager.hpp"

#include <glm/glm/gtc/matrix_transform.hpp>
#include <glm/glm/gtc/type_ptr.hpp>

OrbitCameraController::OrbitCameraController() : m_Radius(2.5f) 
{
	m_DebugName = "Orbit Camera";
	m_Yaw = -M_PI_OVER_2;
	m_Pitch = 0.0f;
}

void OrbitCameraController::Update(float cpuDeltaTimeMS)
{
	CameraControllerBase::Update(cpuDeltaTimeMS);

	m_Pitch = std::clamp(m_Pitch, -M_PI_OVER_2, M_PI_OVER_2);

	m_Position.x = m_Target.x + m_Radius * cosf(m_Pitch) * cosf(m_Yaw);
	m_Position.y = m_Target.y + m_Radius * sinf(m_Pitch);
	m_Position.z = m_Target.z + m_Radius * sinf(m_Yaw) * cosf(m_Pitch);

	m_ForwardVec = glm::normalize(m_Target - m_Position);
	m_RightVec = glm::cross(m_ForwardVec, m_UpVec);

	m_ViewMatrix = glm::lookAt(m_Position, m_Target, m_UpVec);

	m_ViewMatrixNeedsUpdate = false;
}

void OrbitCameraController::Translate(glm::vec3 offset)
{
	CameraControllerBase::Translate(offset);
	m_Target += glm::mat3(m_RightVec, m_UpVec, m_ForwardVec) * offset * m_TranslationSensitivity;
	m_ViewMatrixNeedsUpdate = true;
}

void OrbitCameraController::Rotate(float yawAngleRadians, float pitchAngleRadians)
{
	m_Yaw += yawAngleRadians * m_RotationSensitivity;
	m_Pitch += pitchAngleRadians * m_RotationSensitivity;

	m_ViewMatrixNeedsUpdate = true;
}

void OrbitCameraController::ShowSettingsUI()
{
	CameraControllerBase::ShowSettingsUI();

	UIManager::SeparatorText("Arcball Settings");

	m_ViewMatrixNeedsUpdate |= UIManager::InputDragFloat3("Orbit Center", glm::value_ptr(m_Target), 0.01f);
	m_ViewMatrixNeedsUpdate |= UIManager::InputDragFloat("Orbit Radius", m_Radius, 0.01f);
	m_ViewMatrixNeedsUpdate |= UIManager::InputDragFloat("Yaw Angle (Radians)", m_Yaw, 0.01f);
	m_ViewMatrixNeedsUpdate |= UIManager::InputDragFloat("Pitch Angle (Radians)", m_Pitch, 0.01f);
}

