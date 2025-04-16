#include "OrbitCameraController.hpp"

#include <Core/EngineImGui.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

void OrbitCameraController::rotateAzimuth(float radians)
{
	m_Yaw = fmodf(m_Yaw + radians, M_PI_TIMES_2);
	m_bIsUpdated = true;
}

void OrbitCameraController::rotatePolar(float radians)
{
	const float epsilon = 0.001f;
	m_Pitch = glm::clamp(m_Pitch + radians, -M_PI_OVER_2 + epsilon, M_PI_OVER_2 - epsilon);
	m_bIsUpdated = true;
}

void OrbitCameraController::updatePosition()
{
	m_Position.x = m_Target.x + m_Rho * cosf(m_Pitch) * cosf(m_Yaw);
	m_Position.y = m_Target.y + m_Rho * sinf(m_Pitch);
	m_Position.z = m_Target.z + m_Rho * cosf(m_Pitch) * sinf(m_Yaw);

	m_ForwardVec = glm::normalize(m_Target - m_Position);
	m_UpVec = glm::vec3(0,1,0);
	m_RightVec = glm::normalize(glm::cross(m_UpVec, m_ForwardVec));
}

void OrbitCameraController::rotate(float azimuthAngleRadians, float polarAngleRadians)
{
	rotateAzimuth(azimuthAngleRadians);
	rotatePolar(polarAngleRadians);
	updatePosition();
	m_bIsUpdated = true;
}

void OrbitCameraController::pan(glm::vec2 offset)
{
	m_Target += m_RightVec * offset.x;
	m_Target += m_UpVec * offset.y;

	updatePosition();

	m_bIsUpdated = true;
}

void OrbitCameraController::zoom(float amount)
{
	m_Rho = glm::max(0.01f, m_Rho - amount);
	updatePosition();

	m_bIsUpdated = true;
}

bool OrbitCameraController::ui()
{
	bool needsUpdate = false;

	UIManager::text("Controller type : Arcball ");

	needsUpdate |= UIManager::inputDragFloat3("Sphere Center", glm::value_ptr(m_Target));
	needsUpdate |= UIManager::inputFloat("SphereRadius", m_Rho);
	needsUpdate |= UIManager::inputFloat("Azimuth Angle (Radians)", m_Yaw);
	needsUpdate |= UIManager::inputFloat("Polar Angle (Radians)", m_Pitch);
	UIManager::inputDragFloat("Pan Sensitivity", m_PanSensitivity, 0.001f);
	UIManager::inputDragFloat("Zoom Sensitivity", m_ZoomSensitivity, 0.001f);

	return needsUpdate;
}

void OrbitCameraController::moveForward(float amount)
{
	ICameraController::moveForward(amount);
	m_Target += m_ForwardVec * amount;
}

void OrbitCameraController::moveRight(float amount)
{
	ICameraController::moveRight(amount);
	m_Target += m_RightVec * amount;
}

void OrbitCameraController::moveUp(float amount)
{
	ICameraController::moveRight(amount);
	m_Target += m_UpVec * amount;
}

