#pragma once

#include <Core/CommonIncludes.h>
#include <Core/Graphics/CommonRendererResources.hpp>
#include <Core/Graphics/RenderBackends/RenderBackend.h>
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
	bool Init(const char* appName) final override;
	void Update(float cpuDeltaTimeMs, float timeMs) final override;
	void Render() final override;
	void Cleanup() final override;

	virtual void SampleInit() = 0;
	virtual void SampleUpdate(float deltaTimeMs, float timeMs) = 0;
	virtual void SampleRender() = 0;
	virtual void SampleCleanup() = 0;

	virtual void SampleOnWindowResize(uint32_t width, uint32_t height) = 0;
	virtual void SampleOnLeftMouseButtonDown(uint32_t x, uint32_t y) = 0;
	virtual void SampleOnMiddleMouseButtonDown(uint32_t x, uint32_t y) = 0;
	virtual void SampleOnRightMouseButtonDown(uint32_t x, uint32_t y) = 0;
	virtual void SampleOnMouseMove(uint32_t x, uint32_t y) = 0;
	virtual void SampleOnMouseWheel(int zDelta) = 0;
private:
	void OnWindowResize(uint32_t width, uint32_t height) final override;
	void OnLeftMouseButtonDown(uint32_t x, uint32_t y) final override;
	void OnMiddleMouseButtonDown(uint32_t x, uint32_t y) final override;
	void OnRightMouseButtonDown(uint32_t x, uint32_t y) final override;
	void OnMouseMove(uint32_t x, uint32_t y) final override;
	void OnMouseWheel(int zDelta) final override;
protected:
	Camera m_UserCamera;
	Camera m_EditorCamera;
	CommonRendererResources m_CommonRenderResources;

	RenderBackend* m_pRenderBackend = nullptr;
};