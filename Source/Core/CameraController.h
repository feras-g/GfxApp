#pragma once

#include <glm/glm.hpp>

static constexpr float M_PI = 3.141592;
static constexpr float M_PI_TIMES_2 = 6.283185;
static constexpr float M_PI_OVER_2 = 1.570796;

class ICameraController
{
public:
	/* 
		Translates the camera position by a given offset.

		@param tx, ty, tz[in]	 The camera translation offsets
		
		return void
	*/

	virtual void translate(float x, float y, float z) = 0;

	constexpr bool isUpdated() { return m_bIsUpdated; }

	glm::vec3 const& getPosition() const { return m_Position; }
	glm::vec3 const& getTarget() const { return m_Target; }
	glm::vec3 const& getUpVector() const { return m_Up; }

	void setTarget(glm::vec3 target) { m_Target = target; m_bIsUpdated = true; }
	void setPosition(glm::vec3 position) { m_Position = position; m_bIsUpdated = true; }
	void setUpVector(glm::vec3 up) { m_Up = up; m_bIsUpdated = true; }

protected:
	bool m_bIsUpdated = false;

	glm::vec3 m_Up{ 0.0f, 1.0f, 0.0f };
	glm::vec3 m_Position{ 0.0f, 0.0f, 1.0f };
	glm::vec3 m_Target{ 0.0f, 0.0f, 1.0f };
};

class FlyCameraController : public ICameraController
{
public:
	virtual void translate(float tx, float ty, float tz) final override;
	void rotate();
};

class OrbitCameraController : public ICameraController
{
public:
	void translate(float tx, float ty, float tz) final override;
	void rotate(float yawAngleRadians, float pitchAngleRadians);
	void pan(glm::vec2 offset);
	void zoom(float amount);

	void setRadius(float radius) { m_Rho = radius;	updatePosition(); }
	void setAzimuthAngle(float angleRadians) { m_Theta = angleRadians;	updatePosition(); }
	void setPolarAngle(float angleRadians) { m_Phi = angleRadians;	updatePosition(); }

	bool ui();
	void updatePosition();

protected:
	void rotateAzimuth(float radians);
	void rotatePolar(float radians);

	const char* m_DebugName = "OrbitCameraController";
	// Camera position in cartesian coordinates
	// Arcball sphere center - camera is rotated around this point

	float m_kMinimumRadius = 0.0f;
	float m_Rho = 0.0f; // Radius of the sphere

	float m_Phi = 0.0f; // Polar angle - Inclination - [0; PI]
	float m_Theta = -M_PI_OVER_2; // Azimuth -  [0; 2*PI]

	glm::vec3 m_ForwardVec{0.0f, 0.0f, -1.0f};
	glm::vec3 m_RightVec{ 1.0f, 0.0f, 0.0f };
	glm::vec3 m_UpVec{ 0.0f, 1.0f, 0.0f };

	float m_PanSensitivity = 2;
	float m_ZoomSensitivity = 2;
};
