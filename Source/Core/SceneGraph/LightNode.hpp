#ifndef LIGHT_NODE_H
#define LIGHT_NODE_H

#include "SceneNode.hpp"

struct Light;

class LightNode : public SceneNode
{
public:
	LightNode(Light* light, std::string name);
	virtual void Update(float deltaTimeMs) final override;
	Light* GetLight();
protected:
	Light* m_LightPtr = nullptr;
};

#endif // !LIGHT_NODE_H