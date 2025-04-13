#include "SceneNode.hpp"

#include<Core/Graphics/Mesh.h>
#include<Core/Graphics/Components/RenderBackend.h>

#include<glm/ext/matrix_transform.hpp>

SceneNode::SceneNode() : parent(nullptr), mesh(nullptr), 
	localTransform(glm::identity<glm::mat4>()), worldTransform(glm::identity<glm::mat4>())
{
}

SceneNode::SceneNode(Mesh* mesh) : parent(nullptr), mesh(mesh),
	localTransform(glm::identity<glm::mat4>()), worldTransform(glm::identity<glm::mat4>())
{
}

void SceneNode::AddChild(SceneNode* child)
{
	children.push_back(child);
	child->parent = this;
}

void SceneNode::Update(float timeMs)
{
	if (parent)
	{
		worldTransform = parent->worldTransform * localTransform;
	}
	else
	{
		worldTransform = localTransform;
	}

	for (SceneNode* child : children)
	{
		child->Update(timeMs);
	}
}

void SceneNode::Draw(RenderBackend& renderBackend, CommandBuffer& cmdBuffer, const GraphicsPipeline& graphicsPipeline) const
{
	if (mesh)
	{
		renderBackend.bindDescriptorSet(cmdBuffer, 1, graphicsPipeline, mesh->getDescriptorSet());

		MeshPushConstant meshPushConstant;
		meshPushConstant.materialId = 0;
		meshPushConstant.debugColor = { 1.0f, 0.0, 1.0f, 1.0f };
		meshPushConstant.worldMatrix = worldTransform;
		renderBackend.pushConstants(cmdBuffer, graphicsPipeline, (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT), 0, sizeof(MeshPushConstant), &meshPushConstant);

		mesh->draw(renderBackend, cmdBuffer);
	}

	for (SceneNode* child : children)
	{
		child->Draw(renderBackend, cmdBuffer, graphicsPipeline);
	}
}

void SceneNode::SetTranslation(float x, float y, float z)
{
	localTransform = glm::translate(localTransform, { x, y, z });
}

void SceneNode::SetTranslation(glm::vec3 value)
{
	SetTranslation(value.x, value.y, value.z);
}

void SceneNode::SetScale(float x, float y, float z)
{
	localTransform = glm::scale(localTransform, {x, y, z});
}

void SceneNode::SetScale(glm::vec3 value)
{
	SetScale(value.x, value.y, value.z);
}

std::vector<SceneNode*>::const_iterator SceneNode::childrenBegin() const
{
	return children.begin();
}

std::vector<SceneNode*>::const_iterator SceneNode::childrenEnd() const
{
	return children.end();
}

SceneNode::~SceneNode()
{
	for (size_t i = 0; i < children.size(); i++)
	{
		delete children[i];
	}
}
