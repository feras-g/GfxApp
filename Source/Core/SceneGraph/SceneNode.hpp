#pragma once

#include <vector>
#include <memory>
#include <string>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

struct CommandBuffer;
class Mesh;
class RenderBackend;
class Renderer;
struct GraphicsPipeline;
struct Light;
struct Joint;
struct Model;

class SceneNode
{
public:
	SceneNode(std::string name);
	SceneNode(Mesh* mesh, std::string name);
	SceneNode(Light* light, std::string name);

	virtual ~SceneNode() = default;

	void AddChild(std::shared_ptr<SceneNode> child);
	virtual void Update(float deltaTimeMs);
	virtual void Draw(RenderBackend& renderBackend, CommandBuffer& cmdBuffer, const GraphicsPipeline& graphicsPipeline) const;

	glm::mat4 & GetLocalTransform();
	glm::mat4 & GetWorldTransform();
	glm::mat4 const & GetLocalTransform() const;
	glm::mat4 const & GetWorldTransform() const;
	std::string GetName() const;
	glm::mat4 const& GetInverseBindMatrix() const;

	/* Overwrites the translation part of the local matrix with a new value. */
	void SetLocalTranslation(glm::vec3 value);

	/* Overwrites the rotation part of the local matrix with a new value. */
	void SetLocalRotation(glm::quat value);

	/* Overwrites the scale part of the local matrix with a new value. */
	void SetLocalScale(glm::vec3 value);

	void SetInverseBindMatrix(const glm::mat4& matrix);

	void SetParent(SceneNode* parent);
	void SetName(const std::string& name);
	void SetLocalTransform(glm::mat4 t);

	bool HasChildren() const;
	bool HasParent() const;

	std::vector<std::shared_ptr<SceneNode>>::const_iterator ChildrenBegin() const;
	std::vector<std::shared_ptr<SceneNode>>::const_iterator ChildrenEnd() const;

	Mesh* m_Mesh = nullptr;
	Joint* m_Joint = nullptr;
	Light* m_Light = nullptr;

	glm::vec3 m_Translation;
	glm::quat m_Rotation;
	glm::vec3 m_Scale;

	SceneNode* m_Parent = nullptr;

protected:

	bool m_LocalTransformNeedsUpdate = true;

	std::string m_Name;
	std::vector<std::shared_ptr<SceneNode>> m_Children;

	glm::mat4 m_LocalTransform; // Transform relative to its parent
	glm::mat4 m_WorldTransform;
	glm::mat4 m_InverseBindMatrix;
};
