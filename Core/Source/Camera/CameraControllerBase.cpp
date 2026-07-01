#include "Camera/CameraControllerBase.hpp"

#include "UI/UIManager.hpp"
#include "Window/Input.hpp"

CameraControllerBase::CameraControllerBase() : m_TranslationSensitivity(0.05f), m_RotationSensitivity(0.15f)
{
}

void CameraControllerBase::Update(float cpuDeltaTimeMS)
{
	InputManager& inputManager = InputManager::Get();

	static const float rotationAmount = m_RotationSensitivity * cpuDeltaTimeMS;
	static const float translationAmount = m_TranslationSensitivity * cpuDeltaTimeMS;

	if (inputManager.IsKeyDown(EngineKey::UpArrow))
	{
		Rotate(0.0f, glm::radians(-rotationAmount));
	}

	if (inputManager.IsKeyDown(EngineKey::DownArrow))
	{
		Rotate(0.0f, glm::radians(rotationAmount));
	}

	if (inputManager.IsKeyDown(EngineKey::RightArrow))
	{
		Rotate(glm::radians(-rotationAmount), 0.0f);
	}

	if (inputManager.IsKeyDown(EngineKey::LeftArrow))
	{
		Rotate(glm::radians(rotationAmount), 0.0f);
	}

	if (inputManager.IsKeyDown(EngineKey::Q))
	{
		Translate({ -translationAmount, 0.0f, 0.0f });
	}

	if (inputManager.IsKeyDown(EngineKey::D))
	{
		Translate({ translationAmount, 0.0f, 0.0f });
	}

	if (inputManager.IsKeyDown(EngineKey::Space))
	{
		Translate({ 0.0f, translationAmount, 0.0f });
	}

	if (inputManager.IsKeyDown(EngineKey::ModShift))
	{
		Translate({ 0.0f, -translationAmount, 0.0f });
	}

	if (inputManager.IsKeyDown(EngineKey::Z))
	{
		Translate({ 0.0f, 0.0f, translationAmount });
	}

	if (inputManager.IsKeyDown(EngineKey::S))
	{
		Translate({ 0.0f, 0.0f, -translationAmount });
	}
}

void CameraControllerBase::Translate(glm::vec3 offset)
{
	m_Position += glm::mat3(m_RightVec, m_UpVec, m_ForwardVec) * offset * m_TranslationSensitivity;
	m_ViewMatrixNeedsUpdate = true;
}

void CameraControllerBase::Rotate(float yawAngleRadians, float pitchAngleRadians)
{
	UNUSED_PARAMETER(yawAngleRadians);
	UNUSED_PARAMETER(pitchAngleRadians);

	m_ViewMatrixNeedsUpdate = true;
}

void CameraControllerBase::Zoom(float offset)
{
	UNUSED_PARAMETER(offset);
	m_ViewMatrixNeedsUpdate = true;
}

void CameraControllerBase::ShowSettingsUI()
{
	UIManager::SeparatorText(m_DebugName.c_str());

	m_ViewMatrixNeedsUpdate |= UIManager::InputDragFloat3("Position", glm::value_ptr(m_Position), 0.1f);
	m_ViewMatrixNeedsUpdate |= UIManager::InputDragFloat3("Target", glm::value_ptr(m_Target), 0.1f);

	m_ViewMatrixNeedsUpdate |= UIManager::InputDragFloat3("Forward Vector", glm::value_ptr(m_ForwardVec), 0.1f);
	m_ViewMatrixNeedsUpdate |= UIManager::InputDragFloat3("Right Vector", glm::value_ptr(m_RightVec), 0.1f);
	m_ViewMatrixNeedsUpdate |= UIManager::InputDragFloat3("Up Vector", glm::value_ptr(m_UpVec), 0.1f);

	m_ViewMatrixNeedsUpdate |= UIManager::InputDragFloat("Translation Sensitivity", m_TranslationSensitivity, 0.01f);
	m_ViewMatrixNeedsUpdate |= UIManager::InputDragFloat("Rotation Sensitivity", m_RotationSensitivity, 0.01f);
}

void CameraControllerBase::SetPosition(glm::vec3 position) { m_Position = position; m_ViewMatrixNeedsUpdate = true; }
void CameraControllerBase::SetTarget(glm::vec3 target) { m_Target = target; m_ViewMatrixNeedsUpdate = true; }
void CameraControllerBase::SetUpVector(glm::vec3 up) { m_UpVec = up; m_ViewMatrixNeedsUpdate = true; }

glm::vec3 const& CameraControllerBase::GetPosition() const { return m_Position; }
glm::vec3 const& CameraControllerBase::GetTarget() const { return m_Target; }
glm::vec3 const& CameraControllerBase::GetUpVector() const { return m_UpVec; }
