#pragma once

#include <vector>
#include <memory>
#include <string>
#include <glm/glm.hpp>

struct CommandBuffer;
class Mesh;
class RenderBackend;
class Renderer;
struct GraphicsPipeline;
struct Light;
struct Joint;

class SceneNode
{
public:
	SceneNode();
	SceneNode(Mesh* mesh, std::string name);
	SceneNode(Light* light, std::string name);

	virtual ~SceneNode() = default;

	void AddChild(std::shared_ptr<SceneNode> child);
	virtual void Update(float timeMs);
	virtual void Draw(RenderBackend& renderBackend, CommandBuffer& cmdBuffer, const GraphicsPipeline& graphicsPipeline) const;

	glm::mat4 & GetLocalTransform();
	glm::mat4 & GetWorldTransform();
	glm::mat4 const & GetLocalTransform() const;
	glm::mat4 const & GetWorldTransform() const;
	std::string GetName() const;
	glm::mat4 const& GetInverseBindMatrix() const;

	Mesh* GetMesh() const;

	void SetTranslation(glm::vec3 value);
	void SetScale(glm::vec3 value);
	void SetRotation(glm::quat value);
	void SetInverseBindMatrix(const glm::mat4& matrix);

	void SetParent(SceneNode* parent);
	void SetName(const std::string& name);
	void SetLocalTransform(glm::mat4 t);

	bool HasChildren() const;
	bool HasMesh() const;
	bool HasParent() const;

	std::vector<std::shared_ptr<SceneNode>>::const_iterator ChildrenBegin() const;
	std::vector<std::shared_ptr<SceneNode>>::const_iterator ChildrenEnd() const;

	Mesh* m_Mesh = nullptr;
	Joint* m_Joint = nullptr;
	Light* m_Light = nullptr;

	glm::vec3 m_Translation;
	glm::vec3 m_Rotation;
	glm::vec3 m_Scale;
	SceneNode* m_Parent = nullptr;

protected:

	std::string m_Name;
	std::vector<std::shared_ptr<SceneNode>> m_Children;

	glm::mat4 m_LocalTransform; // Transform relative to its parent
	glm::mat4 m_WorldTransform;
	glm::mat4 m_InverseBindMatrix;
};
