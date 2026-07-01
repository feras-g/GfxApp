#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_LIGHTINGMANAGER_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_LIGHTINGMANAGER_HPP

#include "RenderBackend/RenderBackend.hpp"
#include "ShaderInclude/Light.hpp"

#include <memory>

class Mesh;

static constexpr size_t kMaxLightsCount = 32;

class LightingManager
{
public:
	void Init(RenderBackend& renderBackend);
	void Update();

	int AddPointLight();
	int AddSpotLight();
	int AddDirectionalLight();

	Light* GetLight(int index);

	unsigned int GetLightsCount();
	unsigned int GetPointLightsCount();
	unsigned int GetSpotLightsCount();
	unsigned int GetDirectionalLightsCount();

	static DescriptorSetLayout const & GetOrCreateDescriptorSetLayout(RenderBackend& renderBackend);

	/* Given a light type, return the corresponding debug mesh */
	static Mesh& GetDebugMesh(const Light& light);

	DescriptorSet const &  GetDescriptorSet();

	static glm::vec4 GetDefaultSpotLightDirection();
	static glm::vec4 GetDefaultDirectionalLightDirection();

private:

	int AddLight(const Light& light);

	Buffer m_LightsBufferGPU;
	Buffer m_LightsCountBufferGPU;

	std::vector<Light> m_Lights;

	int m_TotalLightsCount = 0;
	int m_PointLightsCount = 0;
	int m_SpotLightsCount = 0;
	int m_DirectionalLightsCount = 0;

	DescriptorSet m_DescriptorSet;

	static inline DescriptorSetLayout s_DescriptorSetLayout;

	bool m_IsInitialized = false;
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_LIGHTINGMANAGER_HPP
