#ifndef GFXAPP_CORE_INCLUDE_CAMERA_ORBITCAMERACONTROLLER_HPP
#define GFXAPP_CORE_INCLUDE_CAMERA_ORBITCAMERACONTROLLER_HPP

#include "CameraControllerBase.hpp"

class OrbitCameraController : public CameraControllerBase
{
public:
	OrbitCameraController();

	virtual void ShowSettingsUI() final override;

	void Update(float cpuDeltaTimeMS = 1.0f) final override;

	virtual void Translate(glm::vec3 offset) final override;
	virtual void Rotate(float yawAngleRadians, float pitchAngleRadians) final override;

	void SetRadius(float radius) { m_Radius = radius;	m_ViewMatrixNeedsUpdate = true; }
	void SetYaw(float angleRadians) { m_Yaw = angleRadians;	m_ViewMatrixNeedsUpdate = true; }
	void SetPitch(float angleRadians) { m_Pitch = angleRadians;	m_ViewMatrixNeedsUpdate = true; }

protected:

	float m_kMinimumRadius;
	float m_Radius; // Radius of the arcball sphere

};

#endif  // GFXAPP_CORE_INCLUDE_CAMERA_ORBITCAMERACONTROLLER_HPP
