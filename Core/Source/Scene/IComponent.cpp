#include "Scene/IComponent.hpp"

#include <glm/glm/gtc/matrix_transform.hpp>

IComponent::IComponent() : m_Type(ComponentType::INVALID), m_WorldTransform(glm::identity<glm::mat4>()), m_Name("Unnamed Component")
{

}

ComponentType IComponent::GetComponentType()
{
	return m_Type;
}

void IComponent::SetOwnerNode(SceneNode* owner)
{
	m_OwnerNode = owner;
}
