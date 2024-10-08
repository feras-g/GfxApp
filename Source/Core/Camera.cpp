#include "Camera.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <Core/EngineImGui.h>
#include <Core/Graphics/Components/RenderBackend.h>
#include <Core/Window/Input.h>

Camera::Camera(glm::vec3 pos, glm::vec3 target, glm::vec3 up, float fovDegrees, float aspectRatio, float zNear, float zFar)
	: m_Pos(pos), m_Target(target), m_Up(up), m_fovDegrees(fovDegrees), m_AspectRatio(aspectRatio), m_zNear(zNear), m_zFar(zFar), needsUpdate(true)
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
	m_zNear = zNear; 
	m_zFar = zFar; 
	needsUpdate = true;
}

void Camera::update(float deltaTime)
{
	showUI();

	if (Input::getInstance().isKeyDown(EngineKey_Z))
	{

		controller.translate(shaderInfo.view, m_Pos, m_Target, m_Up, glm::vec3(0, 0, -1) * deltaTime * 0.001f);
		LOG_INFO("Z");
		needsUpdate = true;
	}

	if (Input::getInstance().isKeyDown(EngineKey_S))
	{
		controller.translate(shaderInfo.view, m_Pos, m_Target, m_Up, glm::vec3(0, 0, 1) * deltaTime * 0.001f);
		LOG_INFO("S");
		needsUpdate = true;

	}

	if (Input::getInstance().isKeyDown(EngineKey_Q))
	{
		controller.translate(shaderInfo.view, m_Pos, m_Target, m_Up, glm::vec3(-1, 0, 0) * deltaTime * 0.001f);
		LOG_INFO("Q");
		needsUpdate = true;

	}

	if (Input::getInstance().isKeyDown(EngineKey_D))
	{
		controller.translate(shaderInfo.view, m_Pos, m_Target, m_Up, glm::vec3(1, 0, 0) * deltaTime * 0.001f);
		LOG_INFO("D");
		needsUpdate = true;
	}

	if (Input::getInstance().isKeyDown(EngineKey_Space))
	{
		controller.translate(shaderInfo.view, m_Pos, m_Target, m_Up, glm::vec3(0, -1, 0) * deltaTime * 0.001f);
		LOG_INFO("Space");
		needsUpdate = true;
	}

	if (Input::getInstance().isKeyDown(EngineKey_ModShift))
	{
		controller.translate(shaderInfo.view, m_Pos, m_Target, m_Up, glm::vec3(0, 1, 0) * deltaTime * 0.001f);
		LOG_INFO("Space + Left Shift");
		needsUpdate = true;
	}

	if (needsUpdate)
	{
		controller.updateView(shaderInfo.view, m_Pos, m_Target, m_Up);
		shaderInfo.projection = glm::perspective(glm::radians(m_fovDegrees), m_AspectRatio, m_zNear, m_zFar);
		memcpy(ubo.mapPtr, &shaderInfo, sizeof(Camera::ShaderInfo));
		needsUpdate = false;
	}
}

void Camera::showUI()
{
	needsUpdate |= EngineImGui::inputDragVec4("FOV | Aspect Ratio | zNear | zFar", m_fovDegrees, m_AspectRatio, m_zNear, m_zFar, 0.01f);
	needsUpdate |= EngineImGui::inputDragVec3("Pos", glm::value_ptr(m_Pos), 0.01f);
	needsUpdate |= EngineImGui::inputDragVec3("Target", glm::value_ptr(m_Target), 0.01f);
	needsUpdate |= EngineImGui::inputDragMat4x4("View", glm::value_ptr(shaderInfo.view), 0.01f);
	needsUpdate |= EngineImGui::inputDragMat4x4("Projection", glm::value_ptr(shaderInfo.projection), 0.01f);
}

void Camera::setAspectRatio(float aspectRatio)
{
	this->m_AspectRatio = aspectRatio;
	needsUpdate = true;
}

void Camera::createGPUBuffer(RenderBackend* renderBackend)
{
	ENGINE_ASSERT(renderBackend);

	ubo.debugName = "CameraInfo UBO";
	ubo.desc.usageFlags = BufferDesc::Usage::UNIFORM_BUFFER;
	ubo.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
	ubo.desc.sizeBytes = sizeof(shaderInfo);

	renderBackend->createBuffer(ubo, &shaderInfo, sizeof(shaderInfo));
}
