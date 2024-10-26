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
	m_zNear = glm::min(0.1f, zNear); 
	m_zFar = zFar; 
	m_ProjectionNeedsUpdate = true;
}

void Camera::update(float deltaTime)
{
	InputManager& input = InputManager::getInstance();

	if (input.isKeyDown(EngineKey_UpArrow))
	{
		controller.rotate(0.0f, glm::radians(-0.1f));
		
	}

	if (input.isKeyDown(EngineKey_DownArrow))
	{
		controller.rotate(0.0f, glm::radians(0.1f));
		
	}

	if (input.isKeyDown(EngineKey_RightArrow))
	{
		controller.rotate(glm::radians(0.1f), 0.0f);
		
	}

	if (input.isKeyDown(EngineKey_LeftArrow))
	{
		controller.rotate(glm::radians(-0.1f), 0.0f);
	}

	bool updateUbo = false;
	if (controller.isUpdated())
	{
		shaderInfo.view = glm::lookAt(controller.getPosition(), controller.getCenter(), { 0.0f, 1.0f, 0.0f });
		memcpy(ubo.mapPtr, &shaderInfo, sizeof(Camera::ShaderInfo));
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
	}

}

void Camera::displayUI()
{
	EngineImGui::inputDragFloat("Aspect Ratio : %f", m_AspectRatio);
	EngineImGui::inputDragVec3("Position", glm::value_ptr(controller.getPosition()));
	m_ProjectionNeedsUpdate = controller.showUI();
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

void Camera::zoom(float amount)
{
	controller.zoom(amount);
}
