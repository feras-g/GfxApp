#include "Camera.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <Core/EngineImGui.h>
#include <Core/Graphics/Components/RenderBackend.h>
#include <Core/Window/Input.h>

Camera::Camera(glm::vec3 pos, glm::vec3 target, glm::vec3 up, float fovDegrees, float aspectRatio, float zNear, float zFar)
	: m_Pos(pos), m_Target(target), m_Up(up), m_fovDegrees(fovDegrees), m_AspectRatio(aspectRatio), m_zNear(zNear), m_zFar(zFar), m_ProjectionNeedsUpdate(true)
{
	shaderInfo.view = glm::lookAt(m_Pos, m_Target, m_Up);
	shaderInfo.projection = glm::perspective(glm::radians(fovDegrees), m_AspectRatio, 0.1f, 100.0f);
}

void Camera::init(float fovDegrees, float aspectRatio, float zNear, float zFar)
{
	shaderInfo.view = glm::lookAt(m_Pos, m_Target, m_Up);
	shaderInfo.projection = glm::perspective(glm::radians(fovDegrees), m_AspectRatio, zNear, zFar);
	m_fovDegrees = fovDegrees;
	m_AspectRatio = aspectRatio;
	m_zNear = glm::min(0.01f, zNear); 
	m_zFar = zFar; 
	m_ProjectionNeedsUpdate = true;
}

void Camera::update(float deltaTime)
{
	InputManager& input = InputManager::getInstance();

	const float rotationAmount = 0.1f;
	const float translationAmount = 0.01f;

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


	if (input.isKeyDown(EngineKey_Q))
	{
		controller.pan({ translationAmount, 0});
	}

	if (input.isKeyDown(EngineKey_D))
	{
		controller.pan({ -translationAmount, 0 });
	}

	if (input.isKeyDown(EngineKey_Space))
	{
		controller.pan({ 0, translationAmount });
	}

	if (input.isKeyDown(EngineKey_ModShift))
	{
		controller.pan({ 0, -translationAmount });
	}

	if (input.isKeyDown(EngineKey_Z))
	{
		controller.zoom(translationAmount);
	}

	if (input.isKeyDown(EngineKey_S))
	{
		controller.zoom(-translationAmount);
	}

	bool updateUbo = false;
	if (controller.isUpdated())
	{
		shaderInfo.view = glm::lookAt(controller.getPosition(), controller.getCenter(), { 0.0f, 1.0f, 0.0f });
		updateUbo = true;
	}

	if (m_ProjectionNeedsUpdate)
	{
		shaderInfo.projection = glm::perspective(glm::radians(m_fovDegrees), m_AspectRatio, m_zNear, m_zFar);
		m_ProjectionNeedsUpdate = false;
		updateUbo = true;
	}

	if (updateUbo)
	{
		memcpy(ubo.mapPtr, &shaderInfo, sizeof(Camera::ShaderInfo));
		updateUbo = false;
	}

}

void Camera::displayUI()
{
	EngineImGui::separatorText("Projection Matrix Parameters");
	m_ProjectionNeedsUpdate |= EngineImGui::inputDragFloat("Vertical FOV (degrees)", m_fovDegrees);
	m_ProjectionNeedsUpdate |= EngineImGui::inputDragFloat("Aspect Ratio", m_AspectRatio);
	m_ProjectionNeedsUpdate |= EngineImGui::inputDragFloat("zNear", m_zNear);
	m_ProjectionNeedsUpdate |= EngineImGui::inputDragFloat("zFar", m_zFar);

	EngineImGui::printColumMajorMat4x4(glm::value_ptr(shaderInfo.projection));

	EngineImGui::separatorText("View Matrix Parameters");
	m_ProjectionNeedsUpdate |= controller.displayUI();
	EngineImGui::printColumMajorMat4x4(glm::value_ptr(shaderInfo.view), "Right Vector", "Up Vector", "Forward Vector", "World Space Position");
}

void Camera::setAspectRatio(float aspectRatio)
{
	this->m_AspectRatio = aspectRatio;
	m_ProjectionNeedsUpdate = true;
}

void Camera::createGPUBuffer(RenderBackend* pRenderBackend)
{
	ENGINE_ASSERT(pRenderBackend);

	ubo.debugName = "CameraInfo UBO";
	ubo.desc.usageFlags = BufferDesc::Usage::UNIFORM_BUFFER;
	ubo.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
	ubo.desc.sizeBytes = sizeof(shaderInfo);

	pRenderBackend->createBuffer(ubo, &shaderInfo, sizeof(shaderInfo));
}

void Camera::rotate(glm::vec2 mouseClickPos)
{
	if (m_isFirstLeftClickMouse)
	{
		m_isFirstLeftClickMouse = false;
		m_LastLeftClickMousePos = mouseClickPos;
		LOG_INFO("First click pos {} {}", m_LastLeftClickMousePos.x, m_LastLeftClickMousePos.y);
	}

	glm::vec2 mouseDelta = mouseClickPos - m_LastLeftClickMousePos;
	m_LastLeftClickMousePos = mouseClickPos;
	controller.rotate(glm::radians(mouseDelta.x), glm::radians(mouseDelta.y));
	LOG_INFO("Curr mouse pos {} {}", m_LastLeftClickMousePos.x, m_LastLeftClickMousePos.y);
}

void Camera::pan(glm::vec2 middleMouseClickPos)
{
	if (m_isFirstMiddleClickMouse)
	{
		m_isFirstMiddleClickMouse = false;
		m_LastMiddleClickMousePos = middleMouseClickPos;
	}

	glm::vec2 mouseDelta = middleMouseClickPos - m_LastMiddleClickMousePos;
	m_LastMiddleClickMousePos = middleMouseClickPos;
	controller.pan(mouseDelta * 0.001f);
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
