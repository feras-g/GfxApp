#ifndef GFXAPP_CORE_INCLUDE_SCENE_ICOMPONENT_HPP
#define GFXAPP_CORE_INCLUDE_SCENE_ICOMPONENT_HPP

#ifndef ICOMPONENT_H
#define ICOMPONENT_H

#include "Graphics/RenderBackend/RenderBackend.hpp"
#include "Graphics/Renderer/RendererBase.hpp"
#include "Scene/SceneNode.hpp"

#include "glm/glm/mat4x4.hpp"

#include <string>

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

#endif  // GFXAPP_CORE_INCLUDE_SCENE_ICOMPONENT_HPP