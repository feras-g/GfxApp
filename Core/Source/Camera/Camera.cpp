#include "Camera/Camera.hpp"

#include "UI/UIManager.hpp"
#include "Graphics/RenderBackend/RenderBackend.hpp"

#include <glm/glm/glm.hpp>
#include <glm/glm/gtc/matrix_transform.hpp>
#include <glm/glm/gtc/type_ptr.hpp>

Camera::Camera() : m_FovDegrees(60.0f), m_AspectRatio(1.0f), m_Znear(0.01f), m_Zfar(1000.0f)
{
	InitCameraControllers({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f });

	for (uint32_t frameIdx = 0; frameIdx < NUM_FRAMES_IN_FLIGHT; frameIdx++)
	{
		m_CameraCPUData[frameIdx].view = GetCurrentCameraController().m_ViewMatrix;
		m_CameraCPUData[frameIdx].projection = glm::perspective(glm::radians(m_FovDegrees), m_AspectRatio, m_Znear, m_Zfar);
	}
}

Camera::Camera(float fovDegrees, float aspectRatio, float zNear, float zFar)
	: m_FovDegrees(fovDegrees), m_AspectRatio(aspectRatio), m_Znear(zNear), m_Zfar(zFar)
{
	InitCameraControllers({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f });

	for (uint32_t frameIdx = 0; frameIdx < NUM_FRAMES_IN_FLIGHT; frameIdx++)
	{
		m_CameraCPUData[frameIdx].view = GetCurrentCameraController().m_ViewMatrix;
		m_CameraCPUData[frameIdx].projection = glm::perspective(glm::radians(m_FovDegrees), m_AspectRatio, m_Znear, m_Zfar);
	}
}

Camera::Camera(glm::vec3 pos, glm::vec3 target, glm::vec3 up, float fovDegrees, float aspectRatio, float zNear, float zFar)
	: m_FovDegrees(fovDegrees), m_AspectRatio(aspectRatio), m_Znear(zNear), m_Zfar(zFar)
{
	InitCameraControllers(pos, target, up);

	UpdateProjectionMatrix();

	for (uint32_t frameIdx = 0; frameIdx < NUM_FRAMES_IN_FLIGHT; frameIdx++)
	{
		m_CameraCPUData[frameIdx].view = GetCurrentCameraController().m_ViewMatrix;
		m_CameraCPUData[frameIdx].projection = glm::perspective(glm::radians(fovDegrees), m_AspectRatio, zNear, zFar);
	}
}

glm::mat4& Camera::getView() { return  m_CameraCPUData[RenderBackend::GetCurrentFrameIndex()].view; }
const glm::mat4& Camera::getView() const { return  m_CameraCPUData[RenderBackend::GetCurrentFrameIndex()].view; }
const glm::mat4& Camera::getProjection() const { return  m_CameraCPUData[RenderBackend::GetCurrentFrameIndex()].projection; }

void Camera::Update(float cpuDeltaTimeMS)
{
	GetCurrentCameraController().Update(cpuDeltaTimeMS);
	UpdateViewMatrix();
	UpdateProjectionMatrix();
}

void Camera::ShowSettingsUI()
{
	UIManager::BeginWindow("Camera Settings");

	UIManager::SeparatorText("Camera Projection");

	m_ProjectionNeedUpdate |= UIManager::InputDragFloat("Vertical FOV (degrees)", m_FovDegrees, 0.1f);
	m_ProjectionNeedUpdate |= UIManager::InputDragFloat("Aspect Ratio", m_AspectRatio, 0.1f);
	m_ProjectionNeedUpdate |= UIManager::InputDragFloat("zNear", m_Znear, 0.1f);
	m_ProjectionNeedUpdate |= UIManager::InputDragFloat("zFar", m_Zfar, 0.1f);

	UIManager::PrintColumMajorMat4x4(glm::value_ptr(m_CameraCPUData[RenderBackend::GetCurrentFrameIndex()].projection));

	UIManager::SeparatorText("Camera View");

	if (UIManager::Button("FPS Camera Controller"))
	{
		m_CurrentCameraControllerType = CameraControllerType::FPS;
	}

	UIManager::SameLine();

	if (UIManager::Button("Orbit Camera Controller"))
	{
		m_CurrentCameraControllerType = CameraControllerType::ORBIT;
	}

	GetCurrentCameraController().ShowSettingsUI();
	UIManager::PrintColumMajorMat4x4(glm::value_ptr(m_CameraCPUData[RenderBackend::GetCurrentFrameIndex()].view), "Right Vector", "Up Vector", "Forward Vector", "World Space Position");

	UIManager::EndWindow();
}

void Camera::SetAspectRatio(float aspectRatio)
{
	this->m_AspectRatio = aspectRatio;
}

void Camera::Translate(glm::vec3 offset, float cpuDeltaTimeMS)
{
	GetCurrentCameraController().Translate(offset * cpuDeltaTimeMS);
}

void Camera::Rotate(glm::vec2 mouseClickPos, float cpuDeltaTimeMS)
{
	UNUSED_PARAMETER(cpuDeltaTimeMS);

	static glm::vec2 lastMousePos = glm::vec2(0);

	if (m_beginRotation)
	{
		m_beginRotation = false;
		lastMousePos = mouseClickPos;
	}

	glm::vec2 mouseDelta = mouseClickPos - lastMousePos;
	lastMousePos = mouseClickPos;
	GetCurrentCameraController().Rotate(glm::radians(mouseDelta.x), glm::radians(mouseDelta.y));
}

void Camera::UpdateViewMatrix()
{
	m_CameraCPUData[RenderBackend::GetCurrentFrameIndex()].view = GetCurrentCameraController().m_ViewMatrix;
}

void Camera::UpdateProjectionMatrix()
{
	m_CameraCPUData[RenderBackend::GetCurrentFrameIndex()].projection = glm::perspective(glm::radians(m_FovDegrees), m_AspectRatio, m_Znear, m_Zfar);
	m_CameraCPUData[RenderBackend::GetCurrentFrameIndex()].projection[1][1] *= -1;
	m_ProjectionNeedUpdate = false;
}

void Camera::InitCameraControllers(glm::vec3 viewPosition, glm::vec3 viewTarget, glm::vec3 viewUpVector)
{
	m_CurrentCameraControllerType = CameraControllerType::ORBIT;

	m_CameraControllers =
	{
		std::make_unique<FirstPersonCameraController>(),
		std::make_unique<OrbitCameraController>(),
	};

	m_CameraControllerNames =
	{
		"FPS",
		"Orbit"
	};

	for (int i = 0; i < CameraControllerType::CAMERA_CONTROLLER_COUNT; i++)
	{
		m_CameraControllers[i]->SetPosition(viewPosition);
		m_CameraControllers[i]->SetTarget(viewTarget);
		m_CameraControllers[i]->SetUpVector(viewUpVector);
		m_CameraControllers[i]->Update();
	}
}
