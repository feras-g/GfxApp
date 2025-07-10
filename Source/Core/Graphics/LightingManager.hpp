#pragma once

#include "RenderBackends/RenderBackend.h"
#include "GraphicsResources.hpp"
#include "ShaderDefinitions/Light.h"

#include <memory>

class Mesh;

static constexpr size_t kMaxLightsCount = 2048;

class LightingManager
{
public:
	void Init(RenderBackend& renderBackend);
	void Update();

	size_t AddPointLight();
	size_t AddSpotLight();
	size_t AddDirectionalLight();

	Light& GetLight(size_t index);
	unsigned int GetLightsCount();

	static DescriptorSetLayout const & GetOrCreateDescriptorSetLayout(RenderBackend& renderBackend);

	/* Given a light type, return the corresponding debug mesh */
	static Mesh& GetDebugMesh(const Light& light);

	DescriptorSet const &  GetDescriptorSet();

	static glm::vec4 GetDefaultSpotLightDirection();
	static glm::vec4 GetDefaultDirectionalLightDirection();

private:

	size_t AddLight(const Light& light);

	Buffer m_LightsBufferGPU;
	Buffer m_LightsCountBufferGPU;

	std::vector<Light> m_Lights;

	unsigned int m_ActiveLightsCount = 0;

	DescriptorSet m_DescriptorSet;

	static inline DescriptorSetLayout s_DescriptorSetLayout;

	bool m_IsInitialized = false;
};