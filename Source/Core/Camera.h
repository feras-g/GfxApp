#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <Core/Graphics/GraphicsResources.hpp>

class RenderBackend;

class Camera
{
public:
	Camera() = default;
	Camera(glm::vec3 pos, glm::vec3 target, glm::vec3 up, float fovDegrees, float aspectRatio, float zNear, float zFar);

	void init(float fovDegrees, float aspectRatio, float zNear, float zFar);
	void update();
	void showUI();
	void setAspectRatio(float aspectRatio);
	void createGPUBuffer(RenderBackend* renderBackend);

	enum class CameraControllerType
	{
		FPS, 
		ORBIT
	};

	CameraControllerType cameraControllerType = CameraControllerType::FPS;

	Buffer ubo;

protected:
	bool needsUpdate = true;
	float m_AspectRatio = 1.0f;
	float m_fovDegrees = 60.0f;
	float m_zNear = 0.0f;
	float m_zFar = 100.0f;

	glm::vec3 m_Pos{ 0.0f, 0.0f, 0.0f };
	glm::vec3 m_Target{ 0.0f, 0.0f, -1.0f };
	glm::vec3 m_Up{ 0.0f, 1.0f, 1.0f };

	struct ShaderInfo
	{
		glm::mat4 view = glm::identity<glm::mat4>();
		glm::mat4 projection = glm::identity<glm::mat4>();
	} shaderInfo;
};