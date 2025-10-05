#ifndef LIGHT_COMPONENT_H
#define LIGHT_COMPONENT_H

#include "IComponent.hpp"

struct Light;

class LightComponent : public IComponent
{
public:
	LightComponent(Light* light, std::string name);
	virtual void Update(float deltaTimeMs, glm::mat4 worldTransform);
	Light* GetLight();
protected:
	Light* m_LightPtr = nullptr;
};

#endif // !LIGHT_COMPONENT_H