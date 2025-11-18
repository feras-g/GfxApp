#include "LightComponent.hpp"

#include <Core/Graphics/ShaderDefinitions/Light.h>
#include <Core/Graphics/LightingManager.hpp>

LightComponent::LightComponent(Light* light, SceneNode* ownerNode) : m_LightPtr(light)
{
	m_Type = ComponentType::LIGHT;
	m_OwnerNode = ownerNode;

	if (ownerNode != nullptr)
	{
		ownerNode->SetLightComponent(this);
	}
}

void LightComponent::Update(float deltaTimeMs)
{
	const glm::mat4& worldTransform = m_OwnerNode->GetWorldTransform();
	if (m_LightPtr->type == LIGHT_TYPE_POINTLIGHT || m_LightPtr->type == LIGHT_TYPE_SPOTLIGHT)
	{
		m_LightPtr->position = worldTransform[3];
	}

	if (m_LightPtr->type == LIGHT_TYPE_SPOTLIGHT || m_LightPtr->type == LIGHT_TYPE_DIRECTIONAL)
	{
		m_LightPtr->direction = worldTransform * LightingManager::GetDefaultSpotLightDirection();
	}
}

Light* LightComponent::GetLight()
{
	return m_LightPtr;
}
