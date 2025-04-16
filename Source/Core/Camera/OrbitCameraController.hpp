#pragma once

#include "ICameraController.hpp"



class OrbitCameraController : public ICameraController
{
public:

	virtual void moveForward(float amount) final override;
	virtual void moveRight(float amount) final override;
	virtual void moveUp(float amount) final override;

	void rotate(float yawAngleRadians, float pitchAngleRadians);
	void pan(glm::vec2 offset);
	void zoom(float amount);

	void setRadius(float radius) { m_Rho = radius;	updatePosition(); }
	void setYaw(float angleRadians) { m_Yaw = angleRadians;	updatePosition(); }
	void setPitch(float angleRadians) { m_Pitch = angleRadians;	updatePosition(); }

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

	float m_Pitch = 0.0f; // Y - Polar angle - Inclination - [0; PI]
	float m_Yaw = -M_PI_OVER_2; // XZ - Azimuth -  [0; 2*PI]

	float m_PanSensitivity = 2;
	float m_ZoomSensitivity = 2;
};
