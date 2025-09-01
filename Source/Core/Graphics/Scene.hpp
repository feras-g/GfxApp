#pragma once

#include <vector>
#include <memory>
#include <span>

#include <Core/Graphics/Model.hpp>
#include <Core/Graphics/LightingManager.hpp>
#include <Core/SceneGraph/SceneNode.hpp>

class ForwardRenderer;

class Scene
{
public:
	void Init(RenderBackend& renderBackend);
	bool AddModel(RenderBackend& renderBackend, const char* modelPath);
	void Update(float deltaTimeMs);

	void Draw(RenderBackend& renderBackend, CommandBuffer& cmdBuffer, DescriptorSet& frameDescriptorSet, const ForwardRenderer& forwardRenderer);

	void AddPointLight(glm::vec3 position, glm::vec3 color, float radius);
	void AddSpotLight(glm::vec3 position, glm::vec3 color, glm::vec3 direction, float innerConeCosAngle, float outerConeCosAngle);
	void AddDirectionalLight(glm::vec3 color, glm::vec3 direction);

	LightingManager* GetLightingManager();
	std::vector<std::shared_ptr<Model>>& GetModels();
	SceneNode& GetRootNode();
	void AddNode(std::shared_ptr<SceneNode> node);

	std::shared_ptr<SceneNode> GetNode(size_t nodeIndex) const;

private:
	bool m_isInitialized = false;
	std::vector<std::shared_ptr<Model>> m_Models;
	std::unique_ptr<LightingManager> m_LightingManager;
	std::unique_ptr<SceneNode> m_RootNode;
	std::vector<std::shared_ptr<SceneNode>> m_Nodes;
	std::vector<size_t> m_StaticMeshNodesIndices;
	std::vector<size_t> m_SkinnedMeshNodesIndices;
};