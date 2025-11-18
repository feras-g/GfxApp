#ifndef ICOMPONENT_H
#define ICOMPONENT_H

#include <string>
#include <glm/mat4x4.hpp>
#include <Core/Graphics/RenderBackends/RenderBackend.h>
#include <Core/Graphics/Renderers/RendererBase.hpp>
#include <Core/SceneGraph/SceneNode.hpp>

enum class ComponentType
{
	INVALID = 0,
	MESH    = 1,
	LIGHT   = 2,
};

class IComponent
{
public:
	IComponent();
	virtual void Update(float deltaTimeMs) = 0;
	ComponentType GetComponentType();
	void SetOwnerNode(SceneNode* owner);
protected:
	/* The node which owns this attribute */
	SceneNode* m_OwnerNode;
	ComponentType m_Type;
	std::string m_Name;
	glm::mat4 m_WorldTransform;
};

#endif // !ICOMPONENT_H
