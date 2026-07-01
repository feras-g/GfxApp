#ifndef GFXAPP_CORE_INCLUDE_SCENE_LIGHTCOMPONENT_HPP
#define GFXAPP_CORE_INCLUDE_SCENE_LIGHTCOMPONENT_HPP

#ifndef LIGHT_COMPONENT_H
#define LIGHT_COMPONENT_H

#include "IComponent.hpp"

struct Light;

class LightComponent : public IComponent
{
public:
	LightComponent(Light* light, SceneNode* ownerNode);
	virtual void Update(float deltaTimeMs) final override;
	Light* GetLight();
protected:
	Light* m_LightPtr = nullptr;
};

#endif // !LIGHT_COMPONENT_H
#endif  // GFXAPP_CORE_INCLUDE_SCENE_LIGHTCOMPONENT_HPP