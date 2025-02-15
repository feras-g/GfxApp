#include "Camera.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <Core/EngineImGui.h>
#include <Core/Graphics/Components/RenderBackend.h>
#include <Core/Window/Input.h>

Camera::Camera(glm::vec3 pos, glm::vec3 target, glm::vec3 up, float fovDegrees, float aspectRatio, float zNear, float zFar)
	: m_Position(pos), m_Target(target), m_Up(up), m_fovDegrees(fovDegrees), m_AspectRatio(aspectRatio), m_zNear(zNear), m_zFar(zFar), m_ProjectionNeedsUpdate(true)
{
	setPosition(m_Position);
	setTarget(m_Target);
	updateView();
	updateProj();

}

void Camera::init(float fovDegrees, float aspectRatio, float zNear, float zFar)
{
	setPosition(m_Position);
	setTarget(m_Target);
	m_CameraCPUData.view = glm::lookAt(m_Position, m_Target, m_Up);
	m_CameraCPUData.projection = glm::perspective(glm::radians(fovDegrees), m_AspectRatio, zNear, zFar);
	m_fovDegrees = fovDegrees;
	m_AspectRatio = aspectRatio;
	m_zNear = zNear;
	m_zFar = zFar; 
	m_ProjectionNeedsUpdate = true;
}

void Camera::update(bool canUpdate, float deltaTime)
{
	InputManager& input = InputManager::getInstance();

	if (canUpdate)
	{
		static const float rotationAmount = 0.1f;
		static const float translationAmount = 0.01f;

		if (input.isKeyDown(EngineKey_UpArrow))
		{
			controller.rotate(0.0f, glm::radians(-rotationAmount));
		}

		if (input.isKeyDown(EngineKey_DownArrow))
		{
			controller.rotate(0.0f, glm::radians(rotationAmount));
		}

		if (input.isKeyDown(EngineKey_RightArrow))
		{
			controller.rotate(glm::radians(-rotationAmount), 0.0f);
		}

		if (input.isKeyDown(EngineKey_LeftArrow))
		{
			controller.rotate(glm::radians(rotationAmount), 0.0f);
		}

		if (input.isKeyDown(EngineKey_Z))
		{
			controller.zoom(translationAmount);
		}

		if (input.isKeyDown(EngineKey_S))
		{
			controller.zoom(-translationAmount);
		}

		setPosition(controller.getPosition());
		setTarget(controller.getTarget());

		updateView();
		updateProj();
	}


}

void Camera::displayUI()
{
	EngineImGui::separatorText("User Camera Projection Matrix");
	m_ProjectionNeedsUpdate |= EngineImGui::inputDragFloat("Vertical FOV (degrees)", m_fovDegrees);
	m_ProjectionNeedsUpdate |= EngineImGui::inputDragFloat("Aspect Ratio", m_AspectRatio);
	m_ProjectionNeedsUpdate |= EngineImGui::inputDragFloat("zNear", m_zNear, 0.025f);
	m_ProjectionNeedsUpdate |= EngineImGui::inputDragFloat("zFar", m_zFar, 0.025f);

	EngineImGui::printColumMajorMat4x4(glm::value_ptr(m_CameraCPUData.projection));

	EngineImGui::separatorText("User Camera View Matrix");
	m_ProjectionNeedsUpdate |= controller.displayUI();
	EngineImGui::printColumMajorMat4x4(glm::value_ptr(m_CameraCPUData.view), "Right Vector", "Up Vector", "Forward Vector", "World Space Position");

	if (m_ProjectionNeedsUpdate)
	{
		updateProj();
		m_ProjectionNeedsUpdate = false;
	}
}

void Camera::setAspectRatio(float aspectRatio)
{
	this->m_AspectRatio = aspectRatio;
	m_ProjectionNeedsUpdate = true;
}

void Camera::rotate(glm::vec2 mouseClickPos)
{
	if (m_isFirstMiddleMouseClick)
	{
		m_isFirstMiddleMouseClick = false;
		m_LastMiddleMouseClickPos = mouseClickPos;
	}

	glm::vec2 mouseDelta = (mouseClickPos - m_LastMiddleMouseClickPos) * 0.1f;
	m_LastMiddleMouseClickPos = mouseClickPos;
	controller.rotate(glm::radians(mouseDelta.x), glm::radians(mouseDelta.y));
}

void Camera::pan(glm::vec2 middleMouseClickPos)
{
	if (m_isFirstMiddleMouseClick)
	{
		m_isFirstMiddleMouseClick = false;
		m_LastMiddleMouseClickPos = middleMouseClickPos;
	}

	glm::vec2 mouseDelta = middleMouseClickPos - m_LastMiddleMouseClickPos;
	m_LastMiddleMouseClickPos = middleMouseClickPos;
	controller.pan(-mouseDelta * 0.007f);
}

void Camera::zoom(glm::vec2 rightMouseClickPos)
{
	if (m_isFirstRightClickMouse)
	{
		m_isFirstRightClickMouse = false;
		m_LastRightClickMousePos = rightMouseClickPos;
	}

	glm::vec2 mouseDelta = rightMouseClickPos - m_LastRightClickMousePos;
	m_LastRightClickMousePos = rightMouseClickPos;
	controller.zoom(mouseDelta.x * 0.01f);
}

void Camera::setPosition(glm::vec3 position)
{
	controller.setPosition(position);
	m_Position = position;
}

void Camera::setTarget(glm::vec3 target)
{
	controller.setTarget(target);
	m_Target = target;
}

void Camera::updateView()
{
	m_CameraCPUData.view = glm::lookAt(m_Position, m_Target, m_Up);
}

void Camera::updateProj()
{
	m_CameraCPUData.projection = glm::perspective(glm::radians(m_fovDegrees), m_AspectRatio, m_zNear, m_zFar);
	m_CameraCPUData.projection[1][1] *= -1;
}
