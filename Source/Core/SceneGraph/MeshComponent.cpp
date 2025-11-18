#include "MeshComponent.hpp"

#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/Animation.hpp>
#include <Core/Graphics/Renderers/RendererBase.hpp>

MeshComponent::MeshComponent(Mesh* mesh, std::string name, SceneNode* ownerNode) : m_pMesh(mesh)
{
	m_Type = ComponentType::MESH;
	m_OwnerNode = ownerNode;

	if (ownerNode != nullptr)
	{
		ownerNode->SetMeshComponent(this);
	}
}

void MeshComponent::Update(float deltaTimeMs)
{
	if (m_pSkin != nullptr)
	{
		for (int i = 0; i < m_pSkin->jointNodes.size(); i++)
		{
			m_pSkin->jointMatrices[i] = m_pSkin->jointNodes[i]->GetWorldTransform() * m_pSkin->inverseBindMatrices[i];
			m_pSkin->jointMatrices[i] = glm::inverse(m_OwnerNode->GetWorldTransform()) * m_pSkin->jointMatrices[i];
		}

		/* Update joints GPU buffer */
		memcpy(m_pMesh->GetJointsGPUBuffer().mapPtr, m_pSkin->jointMatrices.data(), sizeof(glm::mat4) * m_pSkin->jointMatrices.size());
	}
}

void MeshComponent::Draw(RenderBackend& renderBackend, CommandBuffer& cmdBuffer, const RendererBase& renderer, const std::span<std::pair<uint32_t, DescriptorSet>>& descriptorSetIdPairs)
{
	static constexpr uint32_t MESH_DESCRIPTOR_SET_INDEX = 1;
	static constexpr uint32_t MESH_JOINTS_DESCRIPTOR_SET_INDEX = 3;

	Mesh* pLastMesh = nullptr;

	GraphicsPipeline const* pLastGraphicsPipeline = nullptr;
	GraphicsPipeline const* pCurrentGraphicsPipeline = nullptr;

	if (m_pMesh->IsSkinned())
	{
		Update(1.0f);
		pCurrentGraphicsPipeline = &renderer.GetSkinnedMeshGraphicsPipeline();
	}
	else
	{
		pCurrentGraphicsPipeline = &renderer.GetStaticMeshGraphicsPipeline();
	}

	if (pCurrentGraphicsPipeline != pLastGraphicsPipeline)
	{
		/* Bind once */
		renderBackend.BindPipeline(cmdBuffer, *pCurrentGraphicsPipeline);
		for (const std::pair<uint32_t, DescriptorSet>& descriptorSetIdPair : descriptorSetIdPairs)
		{
			renderBackend.BindDescriptorSet(cmdBuffer, descriptorSetIdPair.first, *pCurrentGraphicsPipeline, descriptorSetIdPair.second);
		}
		pLastGraphicsPipeline = pCurrentGraphicsPipeline;
	}

	if (m_pMesh != pLastMesh)
	{
		renderBackend.BindVertexBuffer(cmdBuffer, m_pMesh->GetVertexBuffer());
		renderBackend.BindIndexBuffer(cmdBuffer, m_pMesh->GetIndexBuffer());
		renderBackend.BindDescriptorSet(cmdBuffer, MESH_DESCRIPTOR_SET_INDEX, *pCurrentGraphicsPipeline, m_pMesh->GetDescriptorSet());

		if (m_pMesh->IsSkinned())
		{
			renderBackend.BindDescriptorSet(cmdBuffer, MESH_JOINTS_DESCRIPTOR_SET_INDEX, *pCurrentGraphicsPipeline, m_pMesh->GetJointsDescriptorSet());
		}

		pLastMesh = m_pMesh;
	}

	renderBackend.SetPolygonMode(cmdBuffer, PolygonMode::FILL);

	MeshPrimitive::PushConstant meshPushConstant;
	meshPushConstant.worldMatrix = m_OwnerNode->GetWorldTransform();
	for (const MeshPrimitive& submesh : m_pMesh->GetSubMeshList())
	{
		meshPushConstant.materialId = submesh.materialId;
		meshPushConstant.debugColor = submesh.debugColor;
		renderBackend.PushConstants(cmdBuffer, *pCurrentGraphicsPipeline, (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT), 0, sizeof(MeshPrimitive::PushConstant), &meshPushConstant);
		renderBackend.DrawIndexed(submesh.indexCount, m_pMesh->GetInstanceCount(), submesh.firstIndex, 0);
	}
}

void MeshComponent::SetMesh(Mesh* mesh)
{
	m_pMesh = mesh;
}

void MeshComponent::SetSkin(Skin* skin)
{
	m_pSkin = skin;
}
