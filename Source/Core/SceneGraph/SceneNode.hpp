#pragma once

#include <vector>
#include <glm/glm.hpp>

class CommandBuffer;
class Mesh;
class RenderBackend;
class Renderer;
class GraphicsPipeline;

/* https://research.ncl.ac.uk/game/mastersdegree/graphicsforgames/scenegraphs/Tutorial%206%20-%20Scene%20Graphs.pdf */

class SceneNode
{
public:
	SceneNode();
	SceneNode(Mesh* mesh);

	void AddChild(SceneNode* child);
	virtual void Update(float timeMs);
	virtual void Draw(RenderBackend& renderBackend, CommandBuffer& cmdBuffer, const GraphicsPipeline& graphicsPipeline) const;

	void SetTranslation(float x, float y, float z);
	void SetTranslation(glm::vec3 value);

	void SetScale(float x, float y, float z);
	void SetScale(glm::vec3 value);

	void SetLocalTransform(glm::mat4 t);

	std::vector<SceneNode*>::const_iterator childrenBegin() const;
	std::vector<SceneNode*>::const_iterator childrenEnd() const;

	virtual ~SceneNode();
protected:
	SceneNode* parent = nullptr;
	std::vector<SceneNode*> children;

	Mesh* mesh = nullptr;

	glm::mat4 localTransform;
	glm::mat4 worldTransform;
};
