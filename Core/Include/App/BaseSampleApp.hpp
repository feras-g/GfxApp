#ifndef GFXAPP_CORE_INCLUDE_APP_BASESAMPLEAPP_HPP
#define GFXAPP_CORE_INCLUDE_APP_BASESAMPLEAPP_HPP

#include "Graphics/RenderBackend/Vulkan/CommonIncludes.hpp"
#include "Graphics/Frame.hpp"
#include "Graphics/RenderBackend/RenderBackend.hpp"
#include "ShaderInclude/FrameData.hpp"
#include "Window/Window.hpp"
#include "Utils/Logger.hpp"
#include "Camera/Camera.hpp"
#include "App/App.hpp"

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
	Camera* m_pActiveCamera;

	std::array<Frame, NUM_FRAMES_IN_FLIGHT> m_Frames;

	RenderBackend* m_pRenderBackend = nullptr;
};

#endif  // GFXAPP_CORE_INCLUDE_APP_BASESAMPLEAPP_HPP
