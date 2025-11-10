#include "SceneNode.hpp"

#include <memory>

#include<Core/Graphics/Mesh.h>
#include<Core/Graphics/ShaderDefinitions/Light.h>
#include<Core/Graphics/LightingManager.hpp>
#include<Core/Graphics/Animation.hpp>

#include<Core/Graphics/RenderBackends/RenderBackend.h>
#include<Core/Graphics/MeshPrimitive.hpp>
#include<Core/Graphics/Model.hpp>

#include <glm/ext/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>
#include <Core/Util/Timer.h>
#include <Core/SceneGraph/MeshComponent.hpp>
#include <Core/SceneGraph/LightComponent.hpp>

SceneNode::SceneNode() : m_Parent(nullptr), m_Name(""),
m_LocalTransform(glm::identity<glm::mat4>()), m_WorldTransform(glm::identity<glm::mat4>()), m_InverseBindMatrix({ 0 }), m_Translation({ 0 }), m_Rotation(glm::vec4(0, 0, 0, 1)), m_Scale({1}), m_IsLocalTransformDirty(false)
{
}

SceneNode::SceneNode(std::string name) : SceneNode()
{
	m_Name = name;
}

void SceneNode::Update(float deltaTimeMs)
{
	if(m_IsLocalTransformDirty)
	{
		/* Local Transform */
		glm::mat4 T = glm::translate(glm::identity<glm::mat4>(), m_Translation);
		glm::mat4 R = glm::mat4(glm::normalize(glm::quat(m_Rotation.w, m_Rotation.x, m_Rotation.y, m_Rotation.z)));
		glm::mat4 S = glm::scale(glm::identity<glm::mat4>(), m_Scale);
		m_LocalTransform = T * R * S;
		m_IsLocalTransformDirty = false;
	}

	/* World Transform */
	if (m_Parent)
	{
		m_WorldTransform = m_Parent->m_WorldTransform * m_LocalTransform;
	}
	else
	{
		m_WorldTransform = m_LocalTransform;
	}

	for (std::shared_ptr<IComponent>& component : m_Components)
	{
		component->Update(deltaTimeMs, m_WorldTransform);
	}

	for (std::shared_ptr<SceneNode>& child : m_Children)
	{
		child->Update(deltaTimeMs);
	}
}

void SceneNode::Draw(RenderBackend& renderBackend, CommandBuffer& cmdBuffer, const RendererBase& renderer, const std::span<std::pair<uint32_t, DescriptorSet>>& descriptorSetIdPairs)
{
	for (std::shared_ptr<IComponent>& component : m_Components)
	{
		if (component->GetType() == ComponentType::MESH)
		{
			dynamic_cast<MeshComponent*>(component.get())->Draw(renderBackend, m_WorldTransform, cmdBuffer, renderer, descriptorSetIdPairs);
		}
	}
}

glm::mat4 const& SceneNode::GetLocalTransform() const
{
	return m_LocalTransform;
}

glm::mat4 const& SceneNode::GetWorldTransform() const
{
	return m_WorldTransform;
}

void SceneNode::SetLocalTranslation(glm::vec3 value)
{
	m_Translation = value;
	m_IsLocalTransformDirty = true;
}

void SceneNode::SetLocalScale(glm::vec3 value)
{
	m_Scale = value;
	m_IsLocalTransformDirty = true;
}

void SceneNode::SetLocalRotation(glm::vec4 quaternionValue)
{
	m_Rotation = glm::normalize(quaternionValue);
	m_IsLocalTransformDirty = true;
}

void SceneNode::SetName(const std::string& name)
{
	m_Name = name;
}

void SceneNode::SetLocalTransform(glm::mat4 t)
{
	m_LocalTransform = t;

	/* Decompose matrix into T, R, S*/
	m_Translation = t[3];
	m_Scale = { glm::length(glm::vec3(t[0])), glm::length(glm::vec3(t[1])), glm::length(glm::vec3(t[2])) };
	glm::quat q = glm::quat_cast(glm::mat3(glm::normalize(t[0]), glm::normalize(t[1]), glm::normalize(t[2])));
	m_Rotation = { q.x, q.y, q.z, q.w };
	m_IsLocalTransformDirty = false;
}

void SceneNode::MarkLocalTransformAsDirty()
{
	m_IsLocalTransformDirty = true;
}

std::string const& SceneNode::GetName() const
{
	return m_Name;
}

bool SceneNode::IsLeaf()
{
	return m_Children.empty();
}

std::list<std::shared_ptr<SceneNode>>& SceneNode::GetChildren()
{
	return m_Children;
}

void SceneNode::AddChild(const std::shared_ptr<SceneNode>& child)
{
	if (child->m_Parent != nullptr)
	{
		auto& siblings = child->GetParent()->GetChildren();
		siblings.erase(std::remove(siblings.begin(), siblings.end(), child), siblings.end());
	}

	child->m_Parent = this;
	m_Children.push_back(child);
}

void SceneNode::AddComponent(const std::shared_ptr<IComponent>& component)
{
	if (component)
	{
		m_Components.push_back(component);
	}
}

std::vector<std::shared_ptr<IComponent>> SceneNode::GetComponents() const
{
	return m_Components;
}

SceneNode* SceneNode::GetParent() const
{
	return m_Parent;
}
