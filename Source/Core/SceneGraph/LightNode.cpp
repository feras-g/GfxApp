#include "LightNode.hpp"

#include <Core/Graphics/ShaderDefinitions/Light.h>
#include <Core/Graphics/LightingManager.hpp>

LightNode::LightNode(Light* light, std::string name)
{
	m_NodeType = SceneNodeType::LIGHT;
	m_LightPtr = light;

	if (light->type == LIGHT_TYPE_DIRECTIONAL)
	{
		m_Name = "[Directional Light] ";
	}
	else if (light->type == LIGHT_TYPE_POINTLIGHT)
	{
		m_Name = "[Point Light] ";
		SetLocalTranslation(light->position);
		SetLocalScale({ light->radius, light->radius, light->radius });
	}
	else if (light->type == LIGHT_TYPE_SPOTLIGHT)
	{
		m_Name = "[Spot Light] ";
		SetLocalTranslation(light->position);
	}
	else
	{
		m_Name = "[Unknown Light Type] ";
	}

	m_Name += std::string(name);
}

void LightNode::Update(float deltaTimeMs)
{
	SceneNode::Update(deltaTimeMs);
	if (m_LightPtr->type == LIGHT_TYPE_POINTLIGHT)
	{
		m_LightPtr->position = m_WorldTransform[3];
	}

	if (m_LightPtr->type == LIGHT_TYPE_SPOTLIGHT)
	{
		m_LightPtr->position = m_WorldTransform[3];
		m_LightPtr->direction = m_WorldTransform * LightingManager::GetDefaultSpotLightDirection();
	}

	if (m_LightPtr->type == LIGHT_TYPE_DIRECTIONAL)
	{
		m_LightPtr->direction = m_WorldTransform * LightingManager::GetDefaultDirectionalLightDirection();
	}
}

Light* LightNode::GetLight()
{
	return m_LightPtr;
}
