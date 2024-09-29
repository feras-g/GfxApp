#include "Camera.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <Core/EngineImGui.h>
#include <Core/Graphics/Components/RenderBackend.h>

Camera::Camera(glm::vec3 pos, glm::vec3 target, glm::vec3 up, float fovDegrees, float aspectRatio, float zNear, float zFar)
	: m_Pos(pos), m_Target(target), m_Up(up), m_fovDegrees(fovDegrees), m_AspectRatio(aspectRatio), m_zNear(zNear), m_zFar(zFar), needsUpdate(true)
{
	shaderInfo.view = glm::lookAt(m_Pos, m_Target, m_Up);
	shaderInfo.projection = glm::perspective(glm::radians(fovDegrees), m_AspectRatio, 0.1f, 100.0f);
}

void Camera::init(float fovDegrees, float aspectRatio, float zNear, float zFar)
{
	shaderInfo.view = glm::lookAt(m_Pos, m_Target, m_Up);
	shaderInfo.projection = glm::perspective(glm::radians(fovDegrees), m_AspectRatio, 0.1f, 100.0f);
	m_fovDegrees = fovDegrees;
	m_AspectRatio = aspectRatio;
	m_zNear = zNear; 
	m_zFar = zFar; 
	needsUpdate = true;
}

void Camera::update()
{
	showUI();

	if (needsUpdate)
	{
		shaderInfo.view = glm::lookAt(m_Pos, m_Target, m_Up);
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
	ubo.desc.size = sizeof(shaderInfo);

	renderBackend->createBuffer(ubo, &shaderInfo, sizeof(shaderInfo));
}
