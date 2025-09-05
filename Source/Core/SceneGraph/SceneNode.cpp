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
m_LocalTransform(glm::identity<glm::mat4>()), m_WorldTransform(glm::identity<glm::mat4>()), m_InverseBindMatrix({ 0 }), m_Translation({ 0 }), m_Rotation(glm::vec4(0, 0, 0, 1)), m_Scale({1}), m_IsLocalTransformDirty(false)
{
}

SceneNode::SceneNode(Mesh* mesh, std::string name) : m_Parent(nullptr), m_Mesh(mesh), m_Name(name),
m_LocalTransform(glm::identity<glm::mat4>()), m_WorldTransform(glm::identity<glm::mat4>()), m_InverseBindMatrix({ 0 }), m_Translation({ 0 }), m_Rotation(glm::vec4(0, 0, 0, 1)), m_Scale({ 1 }), m_IsLocalTransformDirty(false)
{
	m_Name = "[MESH] " + std::string(name);
}

SceneNode::SceneNode(Light* light, std::string name) : m_Parent(nullptr), m_Light(light), m_Name(name),
m_LocalTransform(glm::identity<glm::mat4>()), m_WorldTransform(glm::identity<glm::mat4>()), m_InverseBindMatrix({ 0 }), m_Translation({ 0 }), m_Rotation(glm::vec4(0, 0, 0, 1)), m_Scale({ 1 }), m_IsLocalTransformDirty(false)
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

void SceneNode::AddChild(std::shared_ptr<SceneNode> child)
{
	m_Children.push_back(child);
	child->m_Parent = this;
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

	if (m_Skin != nullptr && m_Mesh != nullptr)
	{
		for (int i = 0; i < m_Skin->jointNodes.size(); i++)
		{
			m_Skin->jointMatrices[i] = m_Skin->jointNodes[i]->GetWorldTransform() * m_Skin->inverseBindMatrices[i];
			m_Skin->jointMatrices[i] = glm::inverse(m_WorldTransform) * m_Skin->jointMatrices[i];

			/* Update joints GPU buffer */
			memcpy(m_Mesh->GetJointsGPUBuffer().mapPtr, m_Skin->jointMatrices.data(), sizeof(glm::mat4) * m_Skin->jointMatrices.size());
		}
	}

	for (std::shared_ptr<SceneNode>& child : m_Children)
	{
		child->Update(deltaTimeMs);
	}
}

void SceneNode::Draw(RenderBackend& renderBackend, CommandBuffer& cmdBuffer, const GraphicsPipeline& graphicsPipeline)
{
	static constexpr uint32_t MESH_DESCRIPTOR_SET_INDEX = 1;
	static constexpr uint32_t MESH_JOINTS_DESCRIPTOR_SET_INDEX = 3;

	Mesh* pLastMesh = nullptr;

	if (m_Mesh != pLastMesh)
	{
		renderBackend.BindVertexBuffer(cmdBuffer, m_Mesh->GetVertexBuffer());
		renderBackend.BindIndexBuffer(cmdBuffer, m_Mesh->GetIndexBuffer());
		renderBackend.BindDescriptorSet(cmdBuffer, MESH_DESCRIPTOR_SET_INDEX, graphicsPipeline, m_Mesh->GetDescriptorSet());

		if (m_Mesh->IsSkinned())
		{
			renderBackend.BindDescriptorSet(cmdBuffer, MESH_JOINTS_DESCRIPTOR_SET_INDEX, graphicsPipeline, m_Mesh->GetJointsDescriptorSet());
		}

		pLastMesh = m_Mesh;
	}

	MeshPrimitive::PushConstant meshPushConstant;
	meshPushConstant.worldMatrix = m_WorldTransform;
	for (const MeshPrimitive& submesh : m_Mesh->GetSubMeshList())
	{
		meshPushConstant.materialId = submesh.materialId;
		meshPushConstant.debugColor = submesh.debugColor;
		renderBackend.PushConstants(cmdBuffer, graphicsPipeline, (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT), 0, sizeof(MeshPrimitive::PushConstant), &meshPushConstant);
		renderBackend.DrawIndexed(submesh.indexCount, m_Mesh->GetInstanceCount(), submesh.firstIndex, 0);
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

void SceneNode::SetLocalRotation(glm::vec4 quaternionValue)
{
	m_Rotation = glm::normalize(quaternionValue);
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

std::vector<std::shared_ptr<SceneNode>> SceneNode::GetChildren() const
{
	return m_Children;
}