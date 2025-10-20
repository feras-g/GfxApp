#ifndef SCENE_NODE_H
#define SCENE_NODE_H

#include <vector>
#include <memory>
#include <string>
#include <span>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

struct CommandBuffer;
class Mesh;
class RenderBackend;
class RendererBase;
struct GraphicsPipeline;
struct Light;
struct Joint;
struct Skin;
struct Model;
struct DescriptorSet;
class MeshComponent;
class LightComponent;
class IComponent;

class SceneNode
{
public:
	SceneNode();
	SceneNode(std::string name);

	~SceneNode() = default;

	void AddChild(const std::shared_ptr<SceneNode>& child);
	void AddComponent(const std::shared_ptr<IComponent>& component);

	virtual void Update(float deltaTimeMs);

	/*
	
	
	descriptorSetIdPairs An array of descriptor set binding ID - descriptor set pair
	
	*/
	virtual void Draw(RenderBackend& renderBackend, CommandBuffer& cmdBuffer, const RendererBase& renderer, const std::span<std::pair<uint32_t, DescriptorSet>>& descriptorSetIdPairs);

	glm::mat4 const & GetLocalTransform() const;
	glm::mat4 const & GetWorldTransform() const;
	std::string const & GetName() const;

	void SetLocalTranslation(glm::vec3 value);
	void SetLocalRotation(glm::vec4 quaternionValue);
	void SetLocalScale(glm::vec3 value);

	void SetLocalTransform(glm::mat4 t);

	void MarkLocalTransformAsDirty();

	void SetName(const std::string& name);

	bool IsLeaf();

	std::list<std::shared_ptr<SceneNode>>& GetChildren();

	/* Local matrices */
	glm::vec3 m_Translation{ 1.0f,1.0f,1.0f };
	glm::vec4 m_Rotation{ 0.0f, 0.0f, 0.0f, 1.0f }; // Quaternion XYZW
	glm::vec3 m_Scale{ 1.0f,1.0f,1.0f };

	std::vector<std::shared_ptr<IComponent>> GetComponents() const;
	SceneNode* GetParent() const;
protected:
	bool m_IsLocalTransformDirty = false;
	SceneNode* m_Parent = nullptr;
	std::string m_Name;
	std::list<std::shared_ptr<SceneNode>> m_Children;
	std::vector<std::shared_ptr<IComponent>> m_Components;

	LightComponent* m_LightComponent;
	MeshComponent* m_MeshComponent;

	glm::mat4 m_LocalTransform;
	glm::mat4 m_WorldTransform;
	glm::mat4 m_InverseBindMatrix;
};

#endif // !LIGHT_NODE_H