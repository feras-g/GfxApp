#include "CameraController.h"
#include <Core/EngineImGui.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

void FlyCameraController::translate(float tx, float ty, float tz)
{
	m_Position.x += tx;
	m_Position.y += ty;
	m_Position.z += tz;
}

void FlyCameraController::rotate()
{

}

void OrbitCameraController::rotateAzimuth(float radians)
{
	m_Theta = fmodf(m_Theta + radians, M_PI_TIMES_2);
	m_bIsUpdated = true;
}

void OrbitCameraController::rotatePolar(float radians)
{
	const float epsilon = 0.001f;
	m_Phi = glm::clamp(m_Phi + radians, -M_PI_OVER_2 + epsilon, M_PI_OVER_2 - epsilon);
	m_bIsUpdated = true;
}

void OrbitCameraController::updatePosition()
{
	m_Position.x = m_Target.x + m_Rho * cosf(m_Phi) * cosf(m_Theta);
	m_Position.y = m_Target.y + m_Rho * sinf(m_Phi);
	m_Position.z = m_Target.z + m_Rho * cosf(m_Phi) * sinf(m_Theta);

	m_ForwardVec = glm::normalize(m_Target - m_Position);
	m_RightVec = glm::cross(m_UpVec, m_ForwardVec);
	m_UpVec = glm::vec3(0,1,0);
}

void OrbitCameraController::translate(float tx, float ty, float tz)
{
	m_Position.x += m_ForwardVec.x * tx;
	m_Position.y += m_ForwardVec.y * ty;
	m_Position.z += m_ForwardVec.z * tz;

	m_Target.x += m_ForwardVec.x * tx;
	m_Target.y += m_ForwardVec.y * ty;
	m_Target.z += m_ForwardVec.z * tz;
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
	m_Target += m_RightVec * -offset.x;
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
	needsUpdate |= UIManager::inputFloat("Azimuth Angle (Radians)", m_Theta);
	needsUpdate |= UIManager::inputFloat("Polar Angle (Radians)", m_Phi);
	UIManager::inputDragFloat("Pan Sensitivity", m_PanSensitivity, 0.001f);
	UIManager::inputDragFloat("Zoom Sensitivity", m_ZoomSensitivity, 0.001f);

	return needsUpdate;
}