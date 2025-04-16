#include "Camera.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <Core/EngineImGui.h>
#include <Core/Graphics/Components/RenderBackend.h>
#include <Core/Window/Input.h>

Camera::Camera(glm::vec3 pos, glm::vec3 target, glm::vec3 up, float fovDegrees, float aspectRatio, float zNear, float zFar)
	: m_fovDegrees(fovDegrees), m_AspectRatio(aspectRatio), zNear(zNear), m_zFar(zFar)
{
	setPosition(pos);
	setTarget(target);
	setUpVector(up);

	updateView();
	updateProj();
}

void Camera::init(float fovDegrees, float aspectRatio, float zNear, float zFar)
{
	m_CameraCPUData.view = glm::lookAt(controller.getPosition(), controller.getTarget(), controller.getUpVector());
	m_CameraCPUData.projection = glm::perspective(glm::radians(fovDegrees), m_AspectRatio, zNear, zFar);
	m_fovDegrees = fovDegrees;
	m_AspectRatio = aspectRatio;
	zNear = zNear;
	m_zFar = zFar; 
}

void Camera::update(float deltaTimeMs)
{
	InputManager& input = InputManager::Get();

	static const float rotationAmount = 0.1f;
	static const float translationAmount = 0.01 * deltaTimeMs;

	if (input.IsKeyDown(EngineKey::UpArrow))
	{
		controller.rotate(0.0f, glm::radians(-rotationAmount));
	}

	if (input.IsKeyDown(EngineKey::DownArrow))
	{
		controller.rotate(0.0f, glm::radians(rotationAmount));
	}

	if (input.IsKeyDown(EngineKey::RightArrow))
	{
		controller.rotate(glm::radians(-rotationAmount), 0.0f);
	}

	if (input.IsKeyDown(EngineKey::LeftArrow))
	{
		controller.rotate(glm::radians(rotationAmount), 0.0f);
	}

	if (input.IsKeyDown(EngineKey::Z))
	{
		controller.moveForward(-translationAmount);
	}

	if (input.IsKeyDown(EngineKey::S))
	{
		controller.moveForward(translationAmount);
	}

	if (input.IsKeyDown(EngineKey::Q))
	{
		controller.moveRight(translationAmount);
	}

	if (input.IsKeyDown(EngineKey::D))
	{
		controller.moveRight(-translationAmount);
	}

	if (input.IsKeyDown(EngineKey::Space))
	{
		controller.moveUp(translationAmount);
	}

	if (input.IsKeyDown(EngineKey::LeftShift))
	{
		controller.moveUp(-translationAmount);
	}

	setPosition(controller.getPosition());
	setTarget(controller.getTarget());

	updateView();
	updateProj();

}

void Camera::uiEditorMenu()
{
	UIManager::separatorText("User Camera Projection Matrix");
	m_hasUpdatedCameraInEditorMenu = false;
	m_hasUpdatedCameraInEditorMenu |= UIManager::inputFloat("Vertical FOV (degrees)", m_fovDegrees);
	m_hasUpdatedCameraInEditorMenu |= UIManager::inputFloat("Aspect Ratio", m_AspectRatio);
	m_hasUpdatedCameraInEditorMenu |= UIManager::inputFloat("zNear", zNear);
	m_hasUpdatedCameraInEditorMenu |= UIManager::inputFloat("zFar", m_zFar);

	UIManager::printColumMajorMat4x4(glm::value_ptr(m_CameraCPUData.projection));

	UIManager::separatorText("User Camera View Matrix");
	m_hasUpdatedCameraInEditorMenu |= controller.ui();
	UIManager::printColumMajorMat4x4(glm::value_ptr(m_CameraCPUData.view), "Right Vector", "Up Vector", "Forward Vector", "World Space Position");
}

void Camera::setAspectRatio(float aspectRatio)
{
	this->m_AspectRatio = aspectRatio;
}

void Camera::rotate(glm::vec2 mouseClickPos)
{
	static glm::vec2 lastMousePos = glm::vec2(0);
	if (m_beginRotation)
	{
		m_beginRotation = false;
		lastMousePos = mouseClickPos;
	}

	glm::vec2 mouseDelta = (mouseClickPos - lastMousePos) * 0.1f;
	lastMousePos = mouseClickPos;
	controller.rotate(glm::radians(mouseDelta.x), glm::radians(mouseDelta.y));
}

void Camera::pan(glm::vec2 middleMouseClickPos)
{
	static glm::vec2 lastMousePos = glm::vec2(0);

	if (m_beginPan)
	{
		m_beginPan = false;
		lastMousePos = middleMouseClickPos;
	}

	glm::vec2 mouseDelta = middleMouseClickPos - lastMousePos;
	lastMousePos = middleMouseClickPos;
	controller.pan(mouseDelta * 0.007f);
}

void Camera::zoom(glm::vec2 rightMouseClickPos)
{
	static glm::vec2 lastMousePos = glm::vec2(0);

	if (m_beginZoom)
	{
		m_beginZoom = false;
		lastMousePos = rightMouseClickPos;
	}

	glm::vec2 mouseDelta = rightMouseClickPos - lastMousePos;
	lastMousePos = rightMouseClickPos;
	controller.zoom(mouseDelta.x * 0.01f);
}

void Camera::setPosition(glm::vec3 position)
{
	controller.setPosition(position);
}

void Camera::setTarget(glm::vec3 target)
{
	controller.setTarget(target);
}

void Camera::setUpVector(glm::vec3 up)
{
	controller.setUpVector(up);
}

void Camera::updateView()
{
	m_CameraCPUData.view = glm::lookAt(controller.getPosition(), controller.getTarget(), controller.getUpVector());
}

void Camera::updateProj()
{
	m_CameraCPUData.projection = glm::perspective(glm::radians(m_fovDegrees), m_AspectRatio, zNear, m_zFar);
	m_CameraCPUData.projection[1][1] *= -1;
}
