#pragma once

#include <glm/glm.hpp>

static constexpr float M_PI = 3.14159265;
static constexpr float M_PI_TIMES_2 = 6.2831853;
static constexpr float M_PI_OVER_2 = 1.57079632;

class ICameraController
{
public:
	/* 
		Translates the camera position by a given offset and returns the view matrix.

		@param view[out] The resulting view matrix
		@param pos[in, out] The camera position
		@param target[in, out] The camera target
		@param up[in, out] The camera up axis
		@param offset[in]	 The camera translation offset
		
		return void
	*/
	virtual void translate(glm::mat4& view, glm::vec3& pos, glm::vec3& target, glm::vec3& up, const glm::vec3& offset) = 0;
	virtual void rotate() = 0;
	virtual glm::vec3& getPosition() { return m_Position; }

protected:
	glm::vec3 m_Up{ 0.0f, 1.0f, 0.0f };
	glm::vec3 m_Position{ 0.0f, 0.0f, 10.0f }; // Camera position in cartesian coordinates
};

class FlyCameraController : public ICameraController
{
public:
	virtual void translate(glm::mat4& view, glm::vec3& pos, glm::vec3& target, glm::vec3& up, const glm::vec3& translation) final override;
	virtual void rotate() override;
};

class OrbitCameraController
{
public:
	void rotate(float yawAngleRadians, float pitchAngleRadians);
	void pan(glm::vec2 offset);
	void zoom(float amount);

	constexpr bool isUpdated() { return m_bIsUpdated; }

	/* Returns cartesian coordinate position from spherical coordinates */
	glm::vec3& getPosition();
	glm::vec3& getCenter();

	void setCenter(glm::vec3 center) { m_Center = center; m_bIsUpdated = true;}
	void setPosition(glm::vec3 position) { m_Position = position; m_bIsUpdated = true;}
	
	void setRadius(float radius) { m_Rho = radius;	updatePosition(); }
	void setAzimuthAngle(float angleRadians) { m_Theta = angleRadians;	updatePosition(); }
	void setPolarAngle(float angleRadians) { m_Phi = angleRadians;	updatePosition(); }

	bool displayUI();

protected:
	void rotateAzimuth(float radians);
	void rotatePolar(float radians);
	void updatePosition();

	const char* m_DebugName = "OrbitCameraController";
	glm::vec3 m_Position{ 0.0f, 0.0f, 0.0f }; // Camera position in cartesian coordinates
	glm::vec3 m_Center{ 0.0f, 0.0f, 1.0f };	  // Arcball sphere center - camera is rotated around this point

	float m_kMinimumRadius = 0.25f;
	float m_Rho = m_kMinimumRadius; // Radius of the sphere

	float m_Phi = 0.0f; // Polar angle - Inclination - [0; PI]
	float m_Theta = 0.0f; // Azimuth -  [0; 2*PI]

	glm::vec3 m_ForwardVec{0.0f, 0.0f, -1.0f};
	glm::vec3 m_RightVec{ 1.0f, 0.0f, 0.0f };
	glm::vec3 m_UpVec{ 0.0f, -1.0f, 0.0f };

	float m_PanSensitivity = 2;
	float m_ZoomSensitivity = 2;

	bool m_bIsUpdated = false;
};
