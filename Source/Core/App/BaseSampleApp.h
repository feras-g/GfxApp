#pragma once

#include <Core/CommonIncludes.h>
#include <Core/Graphics/Components/RenderBackend.h>
#include <Core/Graphics/FrameData.hpp>
#include <Core/Window/Window.h>
#include <Core/Util/Logger.h>
#include <Core/Camera.h>

/* 
	Base class handling the boilerplate init/update of functionalities usually common to sample apps 
	(i.e default window initialization, camera movement updates ...)
*/

class BaseSampleApp : public App
{
public:
	void init(const char* appName);
	void update(float dt) override;
	virtual void sampleInit() = 0;

	void onWindowSizeChanged(uint32_t width, uint32_t height) override;
	void onMouseMove(uint32_t x, uint32_t y) override;
	void onLeftMouseButtonDown(uint32_t x, uint32_t y) override;
	void onMiddleMouseButtonDown(uint32_t x, uint32_t y) override;
	void onRightMouseButtonDown(uint32_t x, uint32_t y) override;
	void onMouseWheel(int zDelta) override;

protected:
	Camera m_UserCamera;
	Camera m_EditorCamera;
	Camera* m_pCurrentCamera = nullptr;
	bool m_CanMoveCamera = false;

	/* Contains data that is uniform in a given frame (camera, time) */
	std::array<FrameData, RenderBackend::NUM_FRAMES_IN_FLIGHT> m_FrameData;
	void createFrameData();
	void updateFrameData();
};