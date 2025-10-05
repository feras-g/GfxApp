#ifndef ICOMPONENT_H
#define ICOMPONENT_H

#include <string>
#include <glm/mat4x4.hpp>
#include <Core/Graphics/RenderBackends/RenderBackend.h>
#include <Core/Graphics/Renderers/RendererBase.hpp>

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
	virtual void Update(float deltaTimeMs, glm::mat4 worldTransform) = 0;
	ComponentType GetType();
protected:
	ComponentType m_Type;
	std::string m_Name;
	glm::mat4 m_WorldTransform;
};

#endif // !ICOMPONENT_H
