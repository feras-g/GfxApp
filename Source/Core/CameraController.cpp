#include "CameraController.h"
#include <Core/EngineImGui.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>


void FlyCameraController::translate(glm::mat4& view, glm::vec3& pos, glm::vec3& target, glm::vec3& up, const glm::vec3& translation)
{
	pos += translation;
}

void FlyCameraController::rotate()
{

}

void OrbitCameraController::rotateAzimuth(float radians)
{
	m_Theta = fmodf(m_Theta + radians, M_PI_TIMES_2);
	printf("%f\n", m_Theta);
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
	m_Position.x = m_Center.x + m_Rho * cosf(m_Phi) * cosf(m_Theta);
	m_Position.y = m_Center.y - m_Rho * sinf(m_Phi);
	m_Position.z = m_Center.z + m_Rho * cosf(m_Phi) * sinf(m_Theta);

	m_ForwardVec = glm::normalize(m_Center - m_Position);
	m_RightVec = glm::cross(glm::vec3(0, -1, 0), m_ForwardVec);
	m_UpVec = glm::cross(m_RightVec, m_ForwardVec);
}

void OrbitCameraController::rotate(float yawAngleRadians, float pitchAngleRadians)
{
	rotateAzimuth(yawAngleRadians);
	rotatePolar(pitchAngleRadians);
	updatePosition();
	m_bIsUpdated = true;
}

void OrbitCameraController::pan(glm::vec2 offset)
{
	m_Center += m_RightVec * -offset.x;
	m_Center += m_UpVec * -offset.y;

	updatePosition();

	m_bIsUpdated = true;
}

void OrbitCameraController::zoom(float amount)
{
	m_Rho = glm::max(0.01f, m_Rho - amount);
	updatePosition();

	m_bIsUpdated = true;
}

glm::vec3& OrbitCameraController::getPosition()
{
	return m_Position;
}

glm::vec3& OrbitCameraController::getCenter()
{
	return m_Center;
}

bool OrbitCameraController::displayUI()
{
	bool needsUpdate = false;

	EngineImGui::text("Controller type : Arcball ");

	needsUpdate |= EngineImGui::inputDragVec3("Sphere Center", glm::value_ptr(m_Center));
	needsUpdate |= EngineImGui::inputDragFloat("SphereRadius", m_Rho, 0.1f);
	needsUpdate |= EngineImGui::inputDragFloat("Azimuth Angle (Radians)", m_Theta, 0.1f);
	needsUpdate |= EngineImGui::inputDragFloat("Polar Angle (Radians)", m_Phi, 0.1f);
	EngineImGui::inputDragFloat("Pan Sensitivity", m_PanSensitivity, 0.001f);
	EngineImGui::inputDragFloat("Zoom Sensitivity", m_ZoomSensitivity, 0.001f);

	return needsUpdate;
}
