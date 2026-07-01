#ifndef GFXAPP_CORE_INCLUDE_SCENE_SCENE_HPP
#define GFXAPP_CORE_INCLUDE_SCENE_SCENE_HPP

#include "Graphics/Model.hpp"
#include "Graphics/LightingManager.hpp"
#include "Scene/SceneNode.hpp"
#include "Scene/MeshComponent.hpp"
#include "Scene/LightComponent.hpp"

#include <vector>
#include <memory>
#include <span>

class ForwardRenderer;

class Scene
{
public:
	void Init(RenderBackend& renderBackend);
	bool LoadModel(RenderBackend& renderBackend, const char* modelPath);
	void Update(float deltaTimeMs);

	void Draw(RenderBackend& renderBackend, CommandBuffer& cmdBuffer, DescriptorSet& frameDescriptorSet, const ForwardRenderer& forwardRenderer);

	void AddMesh(std::shared_ptr<MeshComponent>& mesh);
	std::shared_ptr<SceneNode> AddPointLight(glm::vec3 position, glm::vec3 color, float radius);
	std::shared_ptr<SceneNode> AddSpotLight(glm::vec3 position, glm::vec3 color, glm::vec3 direction, float innerConeCosAngle, float outerConeCosAngle);
	std::shared_ptr<SceneNode> AddDirectionalLight(glm::vec3 color, glm::vec3 direction);

	LightingManager* GetLightingManager();
	std::vector<std::shared_ptr<Model>>& GetModels();
	std::shared_ptr<SceneNode>& GetRootNode();
	void AddNode(std::shared_ptr<SceneNode> node);

private:
	std::shared_ptr<SceneNode> CreateLightNode(std::string name, Light* light);
	bool m_IsInitialized = false;
	std::vector<std::shared_ptr<Model>> m_Models;
	std::unique_ptr<LightingManager> m_LightingManager;
	std::shared_ptr<SceneNode> m_RootNode;
	std::vector<std::shared_ptr<SceneNode>> m_Nodes;

	std::vector<std::shared_ptr<MeshComponent>> m_MeshComponents;
	std::vector<std::shared_ptr<LightComponent>> m_LightComponents;
};

#endif  // GFXAPP_CORE_INCLUDE_SCENE_SCENE_HPP
