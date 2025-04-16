#pragma once

#include <Core/CommonIncludes.h>
#include <Core/Graphics/CommonRendererResources.hpp>
#include <Core/Graphics/Components/RenderBackend.h>
#include <Core/Graphics/FrameData.hpp>
#include <Core/Window/Window.h>
#include <Core/Util/Logger.h>
#include <Core/Camera/Camera.h>

/* 
	Base class handling the boilerplate init/update of functionalities usually common to sample apps 
	(i.e default window initialization, camera movement updates, UI ...)
*/

class BaseSampleApp : public App
{
public:
	void init(const char* appName);
	void update(float deltaTimeMs, float timeMs) override;
	void cleanup() override;
	virtual void sampleInit() = 0;

	void onWindowSizeChanged(uint32_t width, uint32_t height) override;
	void onLeftMouseButtonDown(uint32_t x, uint32_t y) override;
	void onMiddleMouseButtonDown(uint32_t x, uint32_t y) override;
	void onRightMouseButtonDown(uint32_t x, uint32_t y) override;
	void onMouseMove(uint32_t x, uint32_t y) override;
	void onMouseWheel(int zDelta) override;

	void uiCameraEditor();

protected:
	Camera m_UserCamera;
	Camera m_EditorCamera;
	CommonRenderResources m_CommonRenderResources;

	RenderBackend* m_pRenderBackend = nullptr;
	bool m_CanUpdateCamera = false;
};