#include "SceneNode.hpp"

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

SceneNode::SceneNode(std::string name) : m_Parent(nullptr), m_Mesh(nullptr), m_Name(name),
m_LocalTransform(glm::identity<glm::mat4>()), m_WorldTransform(glm::identity<glm::mat4>()), m_InverseBindMatrix({ 0 }), m_Translation({ 0 }), m_Rotation(glm::identity<glm::quat>()), m_Scale({1}), m_IsLocalTransformDirty(false)
{
}

SceneNode::SceneNode(Mesh* mesh, std::string name) : m_Parent(nullptr), m_Mesh(mesh), m_Name(name),
m_LocalTransform(glm::identity<glm::mat4>()), m_WorldTransform(glm::identity<glm::mat4>()), m_InverseBindMatrix({ 0 }), m_Translation({ 0 }), m_Rotation(glm::identity<glm::quat>()), m_Scale({ 1 }), m_IsLocalTransformDirty(false)
{
	m_Name = "[MESH] " + std::string(name);
}

SceneNode::SceneNode(Light* light, std::string name) : m_Parent(nullptr), m_Light(light), m_Name(name),
m_LocalTransform(glm::identity<glm::mat4>()), m_WorldTransform(glm::identity<glm::mat4>()), m_InverseBindMatrix({ 0 }), m_Translation({ 0 }), m_Rotation(glm::identity<glm::quat>()), m_Scale({ 1 }), m_IsLocalTransformDirty(false)
{
	ENGINE_ASSERT(m_Light);

	if (m_Light->type == LIGHT_TYPE_DIRECTIONAL)
	{
		m_Name = "[Directional Light] ";
	}
	else if (m_Light->type == LIGHT_TYPE_POINTLIGHT)
	{
		m_Name = "[Point Light] ";
		SetLocalTranslation(m_Light->position);
		SetLocalScale({ m_Light->radius, m_Light->radius, m_Light->radius });
	}
	else if (m_Light->type == LIGHT_TYPE_SPOTLIGHT)
	{
		m_Name = "[Spot Light] ";
		SetLocalTranslation(m_Light->position);
	}
	else
	{
		m_Name = "[Unknown Light Type] ";
	}

	m_Name += std::string(name);
}

SceneNode::SceneNode(Model* model, std::string name) : m_Parent(nullptr), m_Mesh(nullptr), m_Model(model), m_Name(name),
m_LocalTransform(glm::identity<glm::mat4>()), m_WorldTransform(glm::identity<glm::mat4>()), m_InverseBindMatrix({ 0 }), m_Translation({ 0 }), m_Rotation(glm::identity<glm::quat>()), m_Scale({ 1 }), m_IsLocalTransformDirty(false)
{
	m_Name = "[MODEL] " + std::string(name);
}

void SceneNode::AddChild(std::shared_ptr<SceneNode> child)
{
	m_Children.push_back(child);
	child->m_Parent = this;
}

void SceneNode::Update(float deltaTimeMs)
{
	if (m_Light)
	{
		if (m_Light->type == LIGHT_TYPE_POINTLIGHT)
		{
			m_Light->position = m_WorldTransform[3];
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

	if(m_IsLocalTransformDirty)
	{
		/* Local Transform */
		glm::mat4 T = glm::translate(glm::identity<glm::mat4>(), m_Translation);
		glm::mat4 R = glm::mat4(m_Rotation);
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

	for (std::shared_ptr<SceneNode>& child : m_Children)
	{
		child->Update(deltaTimeMs);
	}
}

void SceneNode::Draw(RenderBackend& renderBackend, CommandBuffer& cmdBuffer, const GraphicsPipeline& graphicsPipeline) const
{
	static constexpr uint32_t MESH_DESCRIPTOR_SET_INDEX = 1;
	static constexpr uint32_t MESH_JOINTS_DESCRIPTOR_SET_INDEX = 3;

	Mesh* pMesh = m_Mesh;

	Mesh* pLastMesh = nullptr;

	if (pMesh != nullptr)
	{
		if (pMesh != pLastMesh)
		{
			renderBackend.BindVertexBuffer(cmdBuffer, pMesh->GetVertexBuffer());
			renderBackend.BindIndexBuffer(cmdBuffer, pMesh->GetIndexBuffer());
			renderBackend.BindDescriptorSet(cmdBuffer, MESH_DESCRIPTOR_SET_INDEX, graphicsPipeline, pMesh->GetDescriptorSet());
			//renderBackend.BindDescriptorSet(cmdBuffer, MESH_JOINTS_DESCRIPTOR_SET_INDEX, graphicsPipeline, pMesh->GetDescriptorSet());

			pLastMesh = pMesh;
		}

		MeshPrimitive::PushConstant meshPushConstant;
		meshPushConstant.worldMatrix = m_WorldTransform;
		for (const MeshPrimitive& submesh : pMesh->GetSubMeshList())
		{
			meshPushConstant.materialId = submesh.materialId;
			meshPushConstant.debugColor = submesh.debugColor;
			renderBackend.PushConstants(cmdBuffer, graphicsPipeline, (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT), 0, sizeof(MeshPrimitive::PushConstant), &meshPushConstant);
			renderBackend.DrawIndexed(submesh.indexCount, 1, submesh.firstIndex, 0);
		}
	}

	for (std::shared_ptr<SceneNode> child : m_Children)
	{
		child->Draw(renderBackend, cmdBuffer, graphicsPipeline);
	}
}

glm::mat4 const& SceneNode::GetLocalTransform() const
{
	return m_LocalTransform;
}

glm::mat4 const & SceneNode::GetWorldTransform() const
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

void SceneNode::SetLocalRotation(glm::quat value)
{
	m_Rotation = value;
	m_IsLocalTransformDirty = true;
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
	m_IsLocalTransformDirty = false;
}

std::vector<std::shared_ptr<SceneNode>>::const_iterator SceneNode::ChildrenBegin() const
{
	return m_Children.begin();
}

std::vector<std::shared_ptr<SceneNode>>::const_iterator SceneNode::ChildrenEnd() const
{
	return m_Children.end();
}

std::string const& SceneNode::GetName() const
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

bool SceneNode::HasChildren() const
{
	return not m_Children.empty();
}

bool SceneNode::HasParent() const
{
	return m_Parent != nullptr;
}
