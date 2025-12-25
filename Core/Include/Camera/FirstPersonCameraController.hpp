#pragma once

#include "CameraControllerBase.hpp"

class FirstPersonCameraController : public CameraControllerBase
{
public:
	FirstPersonCameraController();

	virtual void Update(float cpuDeltaTimeMS);
	virtual void Rotate(float yawAngleRadians, float pitchAngleRadians) final override;
	virtual void Zoom(float offset) final override;
};