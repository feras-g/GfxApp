#include "SceneNode.hpp"

#include<Core/Graphics/Mesh.h>
#include<Core/Graphics/ShaderDefinitions/Light.h>
#include<Core/Graphics/LightingManager.hpp>
#include<Core/Graphics/Animation.hpp>

#include<Core/Graphics/RenderBackends/RenderBackend.h>

#include <glm/ext/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>

SceneNode::SceneNode() : m_Parent(nullptr), m_Mesh(nullptr), m_Name("Unnamed Node"),
	m_LocalTransform(glm::identity<glm::mat4>()), m_WorldTransform(glm::identity<glm::mat4>()), m_InverseBindMatrix({ 0 }), m_Translation({0}), m_Rotation({0}), m_Scale({1})
{
}

SceneNode::SceneNode(Mesh* mesh, std::string name) : m_Parent(nullptr), m_Mesh(mesh), m_Name(name),
	m_LocalTransform(glm::identity<glm::mat4>()), m_WorldTransform(glm::identity<glm::mat4>()), m_InverseBindMatrix({0}), m_Translation({0}), m_Rotation({0}), m_Scale({1})
{
	m_Name = "[MESH] " + std::string(name);
}

SceneNode::SceneNode(Light* light, std::string name) : m_Parent(nullptr), m_Light(light), m_Name(name),
m_LocalTransform(glm::identity<glm::mat4>()), m_WorldTransform(glm::identity<glm::mat4>()), m_InverseBindMatrix({ 0 }), m_Translation({ 0 }), m_Rotation({ 0 }), m_Scale({ 1 })
{
	ENGINE_ASSERT(m_Light);

	if (m_Light->type == LIGHT_TYPE_DIRECTIONAL)
	{
		m_Name = "[Directional Light] ";
	}
	else if (m_Light->type == LIGHT_TYPE_POINTLIGHT)
	{
		m_Name = "[Point Light] ";
		SetTranslation(m_Light->position);
		SetScale({ m_Light->radius, m_Light->radius, m_Light->radius });
		//m_Mesh = &LightingManager::GetDebugMesh(*m_Light);
	}
	else if (m_Light->type == LIGHT_TYPE_SPOTLIGHT)
	{
		m_Name = "[Spot Light] ";
		SetTranslation(m_Light->position);
		//m_Mesh = &LightingManager::GetDebugMesh(*m_Light);
	}
	else
	{
		m_Name = "[Unknown Light Type] ";
	}

	m_Name += std::string(name);
}

void SceneNode::AddChild(std::shared_ptr<SceneNode> child)
{
	m_Children.push_back(child);
	child->m_Parent = this;
}

void SceneNode::Update(float timeMs)
{
	if (m_Parent)
	{
		m_WorldTransform = m_Parent->m_WorldTransform * m_LocalTransform;
	}
	else
	{
		m_WorldTransform = m_LocalTransform;
	}

	if (m_Light)
	{
		if (m_Light->type == LIGHT_TYPE_POINTLIGHT)
		{
			m_Light->position = m_WorldTransform[3];
			//m_Light->radius = std::max(std::max(m_WorldTransform[0][0], m_WorldTransform[1][1]), m_WorldTransform[2][1]);
		}

		if (m_Light->type == LIGHT_TYPE_SPOTLIGHT)
		{
			m_Light->position = m_WorldTransform[3];
			m_Light->direction = m_WorldTransform * LightingManager::GetDefaultSpotLightDirection();
		}

		if (m_Light->type == LIGHT_TYPE_DIRECTIONAL)
		{
			m_Light->direction = m_WorldTransform * LightingManager::GetDefaultDirectionalLightDirection();
		}
	}

	for (std::shared_ptr<SceneNode> child : m_Children)
	{
		child->Update(timeMs);
	}
}

void SceneNode::Draw(RenderBackend& renderBackend, CommandBuffer& cmdBuffer, const GraphicsPipeline& graphicsPipeline) const
{
	static constexpr uint32_t MESH_DESCRIPTOR_SET_INDEX = 1;
	if (m_Mesh)
	{
		renderBackend.BindVertexBuffer(cmdBuffer, m_Mesh->GetVertexBuffer());
		renderBackend.BindIndexBuffer(cmdBuffer, m_Mesh->GetIndexBuffer());

		renderBackend.BindDescriptorSet(cmdBuffer, MESH_DESCRIPTOR_SET_INDEX, graphicsPipeline, m_Mesh->GetDescriptorSet());

		Primitive::PushConstant meshPushConstant;
		meshPushConstant.worldMatrix = m_WorldTransform;

		if (m_Light)
		{
			meshPushConstant.materialId = 0;
			meshPushConstant.debugColor = { 1.0f, 0.0f, 1.0f };
			renderBackend.PushConstants(cmdBuffer, graphicsPipeline, (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT), 0, sizeof(Primitive::PushConstant), &meshPushConstant);
			renderBackend.DrawIndexed(m_Mesh->GetIndexCount(), 1, 0, 0);
		}
		else
		{
			for (const Primitive& submesh : m_Mesh->GetSubMeshList())
			{
				meshPushConstant.materialId = submesh.materialId;
				meshPushConstant.debugColor = submesh.debugColor;
				renderBackend.PushConstants(cmdBuffer, graphicsPipeline, (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT), 0, sizeof(Primitive::PushConstant), &meshPushConstant);
				renderBackend.DrawIndexed(submesh.indexCount, 1, submesh.firstIndex, 0);
			}
		}
	}

	for (std::shared_ptr<SceneNode> child : m_Children)
	{
		child->Draw(renderBackend, cmdBuffer, graphicsPipeline);
	}
}

glm::mat4 & SceneNode::GetLocalTransform()
{
	return m_LocalTransform;
}

glm::mat4& SceneNode::GetWorldTransform()
{
	return m_WorldTransform;
}

glm::mat4 const& SceneNode::GetLocalTransform() const
{
	return m_LocalTransform;
}

glm::mat4 const & SceneNode::GetWorldTransform() const
{
	return m_WorldTransform;
}

void SceneNode::SetTranslation(glm::vec3 value)
{
	m_Translation = value;
	m_LocalTransform = glm::translate(m_LocalTransform, m_Translation);
}

void SceneNode::SetScale(glm::vec3 value)
{
	m_Scale = value;
	m_LocalTransform = glm::scale(m_LocalTransform, value);
}

void SceneNode::SetRotation(glm::quat value)
{
	m_LocalTransform = m_LocalTransform * glm::toMat4(value);
}

void SceneNode::SetParent(SceneNode* parent)
{
	m_Parent = parent;
}

void SceneNode::SetName(const std::string& name)
{
	m_Name = name;
}

void SceneNode::SetLocalTransform(glm::mat4 t)
{
	m_LocalTransform = t;
}

std::vector<std::shared_ptr<SceneNode>>::const_iterator SceneNode::ChildrenBegin() const
{
	return m_Children.begin();
}

std::vector<std::shared_ptr<SceneNode>>::const_iterator SceneNode::ChildrenEnd() const
{
	return m_Children.end();
}

std::string SceneNode::GetName() const
{
	return m_Name;
}

void SceneNode::SetInverseBindMatrix(const glm::mat4& matrix)
{
	m_InverseBindMatrix = matrix;
}

glm::mat4 const& SceneNode::GetInverseBindMatrix() const
{
	return m_InverseBindMatrix;
}

Mesh* SceneNode::GetMesh() const
{
	return m_Mesh;
}

bool SceneNode::HasChildren() const
{
	return not m_Children.empty();
}

bool SceneNode::HasMesh() const
{
	return m_Mesh != nullptr;
}

bool SceneNode::HasParent() const
{
	return m_Parent != nullptr;
}
