#include "ICameraController.hpp"

void ICameraController::moveForward(float amount)
{
	m_Position += m_ForwardVec * amount;
}

void ICameraController::moveRight(float amount)
{
	m_Position += m_RightVec * amount;
}

void ICameraController::moveUp(float amount)
{
	m_Position += m_UpVec * amount;
}

void ICameraController::setPosition(glm::vec3 position) { m_Position = position; m_bIsUpdated = true; }
void ICameraController::setTarget(glm::vec3 target) { m_Target = target; m_bIsUpdated = true; }
void ICameraController::setUpVector(glm::vec3 up) { m_UpVec = up; m_bIsUpdated = true; }

glm::vec3 const& ICameraController::getPosition() const { return m_Position; }
glm::vec3 const& ICameraController::getTarget() const { return m_Target; }
glm::vec3 const& ICameraController::getUpVector() const { return m_UpVec; }

constexpr bool ICameraController::isUpdated() const { return m_bIsUpdated; }