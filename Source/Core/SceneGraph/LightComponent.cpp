#include "LightComponent.hpp"

#include <Core/Graphics/ShaderDefinitions/Light.h>
#include <Core/Graphics/LightingManager.hpp>

LightComponent::LightComponent(Light* light, std::string name) : m_LightPtr(light)
{
	m_Type = ComponentType::LIGHT;
}

void LightComponent::Update(float deltaTimeMs, glm::mat4 worldTransform)
{
	if (m_LightPtr->type == LIGHT_TYPE_POINTLIGHT)
	{
		m_LightPtr->position = worldTransform[3];
	}

	if (m_LightPtr->type == LIGHT_TYPE_SPOTLIGHT)
	{
		m_LightPtr->position = worldTransform[3];
		m_LightPtr->direction = worldTransform * LightingManager::GetDefaultSpotLightDirection();
	}

	if (m_LightPtr->type == LIGHT_TYPE_DIRECTIONAL)
	{
		m_LightPtr->direction = worldTransform * LightingManager::GetDefaultDirectionalLightDirection();
	}
}

Light* LightComponent::GetLight()
{
	return m_LightPtr;
}
