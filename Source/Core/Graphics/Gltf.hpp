#pragma once

#include <vector>
#include <span>

#include <glm/glm.hpp>
#include <Core/Graphics/VertexDesc.hpp>
#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/AABB.h>
#include <Core/Graphics/Triangle.hpp>
#include <Core/Graphics/ShaderDefinitions/Material.h>

/* Forward decls */
struct AnimationData;
struct cgltf_material;
struct cgltf_texture;
struct GltfMesh;
struct Joint;
struct Node;
class RenderBackend;
struct Skin;

enum SceneLoadOption
{
	LOAD_OPTION_NONE,
	LOAD_OPTION_FLIP_Y_COORD	/* When loading the verticex, flip the Y for Vulkan. */
};

class GLTFScene
{
public:
	bool createFromFile(RenderBackend& renderBackend, const char* filename, SceneLoadOption loadOptions);

	void update();
	void drawStaticMeshes(RenderBackend& renderBackend, const DescriptorSet& frameDescriptorSet, const GraphicsPipeline& pipeline, CommandBuffer cmdBuffer);
	void drawSkinnedMeshes(RenderBackend& renderBackend, const DescriptorSet& frameDescriptorSet, const GraphicsPipeline& pipeline, CommandBuffer cmdBuffer);

	void updateAnimation(size_t animationIndex, float time);

	bool loadFlipY() { return m_FlipY; };
	
	int sceneGlobalAabbIndex = -1;
	void printSceneStats();

	/* From the materials and textures arrays, create the descriptor set. Must be called after createMaterial/createTextures */

	static void createDescriptorSetLayouts(RenderBackend& renderBackend);

	static inline const uint32_t MATERIALS_BUFFER_BINDING_INDEX = 0;
	static inline const uint32_t TEXTURES_BUFFER_BINDING_INDEX = 1;
	static inline const uint32_t JOINTS_BUFFER_BINDING_INDEX = 2;

	/*
		Descriptor Set 0 : Per Frame info (current frame camera view, projection etc..)
		Descriptor Set 1 : Per Mesh info (current mesh instance info etc..)
		Descriptor Set 2 : Per Scene info (current scene materials, textures etc ..)
	*/

	const uint32_t FRAME_DESCRIPTOR_SET_INDEX = 0;
	const uint32_t MESH_DESCRIPTOR_SET_INDEX = 1;
	const uint32_t SCENE_DESCRIPTOR_SET_INDEX = 2;

	static inline DescriptorSet m_StaticSceneDescriptorSet;
	static inline DescriptorSet m_SceneWithSkinningDescriptorSet;

	static inline DescriptorSetLayout s_StaticMeshDescriptorSetLayout;
	static inline DescriptorSetLayout s_SkinnedMeshDescriptorSetLayout;

	DescriptorBinding m_MaterialsBufferBinding;
	DescriptorBinding m_BindlessTexturesBinding;
	DescriptorBinding m_JointsBufferBinding;

	std::vector<int> rootNodeIndices;

	std::vector<Node> nodes;
	std::vector<GltfMesh> meshNodes;
	std::vector<Joint> joints;
	std::vector<AnimationData> animations;

	std::vector<AABB> aabbs;
	std::vector<Texture> textures;
	std::vector<Skin> skins;

	std::vector<int> staticMeshList;
	std::vector<int> skinnedMeshList;
	std::vector<Material> materials;
	std::vector<std::string> materialNames;
	std::vector<Mesh> meshes;

	glm::mat4 getNodeGlobalMatrix(const Node& node);

protected:
	bool m_FlipY = false;



	std::string m_ModelWorkingDirAbsPath;

	/* Translates and creates cgltf_material/textures to the engine Material/Texture objects */
	void createMaterials(RenderBackend& renderBackend, cgltf_material* cgltfMaterials, size_t cgltfMaterialsCount);
	void createTextures(RenderBackend& renderBackend, cgltf_texture* gltfTextures, uint32_t textureCount);

	void createSceneMeshes(RenderBackend& renderBackend);

	void createDescriptorSet(RenderBackend& renderBackend);
	
	/* List of all resources in this model */
	DescriptorSet m_BindlesssTexturesDescriptorSet;

	/* Material used when the created mesh doesn't have materials */
	Buffer m_MaterialsGPUBuffer;
	DescriptorSet m_MaterialsDescriptorSet;

	Buffer m_MeshSkeletonGPUBuffer;

	BVH m_SceneBVH;
};

/* 
	A primitive is a part of a mesh, describing a section of the vertex/index buffer.
*/
struct GltfMeshPrimitive
{
	uint32_t firstVertex = 0;
	uint32_t vertexCount = 0;
	uint32_t firstIndex = 0;
	uint32_t indexCount = 0;
	uint32_t materialId = 0;

	glm::vec4 debugColor{ 1.0f, 1.0f, 1.0f, 1.0f };

	static inline PushConstantRange pushConstantRange
	{
		0, sizeof(MeshPushConstant), (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT)
	};

	int aabbIndex = -1;
};

struct Node
{
	std::string name = "?";
	int parentNodeIndex = -1;
	int nodeIndex = -1;
	int meshIndex = -1;
	int jointObjectIndex = -1;
	int skinIndex = -1;

	std::vector<int> childNodesIndices;

	/* Joint */
	glm::mat4 inverseBindMatrix = glm::identity<glm::mat4>();	/* The matrix transforming geometry from object space to joint space */

	/* Local transform */
	glm::vec3 translation = glm::vec3(0);
	glm::quat rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
	glm::vec3 scale = glm::vec3(1);
	glm::mat4 localMatrix = glm::identity<glm::mat4>();

	glm::mat4 getLocalMatrix() const
	{
		return glm::translate(glm::mat4(1.0f), translation) * glm::mat4(rotation) * glm::scale(glm::mat4(1.0f), scale) * localMatrix;
	}

	glm::mat4 globalMatrix = glm::identity<glm::mat4>();
};

struct GltfMesh
{
	std::vector<GltfMeshPrimitive> primitives;
	glm::mat4 worldMatrix = glm::identity<glm::mat4>();
	bool isASkinnedMesh = false;
	int meshIndex = -1;
};

struct Joint
{
	/*
	 *	Vertices are transformed into the joint's coordinate space (with an inverseBindMatrix) to make transforms more convenient, then,
	 *	the global transform of the joint is applied (Translation/Rotation).
	 *	The succession of transforming the vertex into the joint's coordinate space,
	 *	then applying joint's global transform is stored inside a single 4x4 matrix, the joint matrix.
	 */
	glm::mat4 jointMatrix = glm::mat4(1.0f);
};

enum AnimationPathType { PATH_INVALID, PATH_TRANSLATION, PATH_ROTATION, PATH_SCALE, PATH_WEIGHTS, PATH_COUNT };
enum InterpolationType { INTERP_LINEAR, INTERP_STEP, INTERP_CUBIC_SPLINE, INTERP_COUNT };

struct AnimationChannel
{
	int targetNodeIndex = -1;
	int samplerIndex = -1;	/* Sampler index inside the animation data */
	AnimationPathType pathType = AnimationPathType::PATH_INVALID;
};

struct AnimationKeyframe
{
	/* Time in seconds, stored in strictly increasing values. */
	std::vector<float> time; 
	std::vector<glm::vec4> value;
};

struct AnimationSampler
{
	InterpolationType interpolationType;
	AnimationKeyframe keyframes;

	int lastKeyframeIndex = 0;

	glm::vec4 sample(float time, AnimationPathType pathType) const
	{
		time = std::fmodf(time, keyframes.time.back());

		/* Find the keyframe interval surrounding the current time */
		for (int i = 0; i < keyframes.time.size() - 1; i++)
		{
			if (time < keyframes.time[i + 1])
			{
				float alpha = (time - keyframes.time[i]) / (keyframes.time[i+1] - keyframes.time[i]);

				if (pathType == AnimationPathType::PATH_ROTATION)
				{
					glm::quat q1;
					q1.x = keyframes.value[i].x;
					q1.y = keyframes.value[i].y;
					q1.z = keyframes.value[i].z;
					q1.w = keyframes.value[i].w;

					glm::quat q2;
					q2.x = keyframes.value[i + 1].x;
					q2.y = keyframes.value[i + 1].y;
					q2.z = keyframes.value[i + 1].z;
					q2.w = keyframes.value[i + 1].w;

					glm::quat qres = glm::slerp(q1, q2, alpha);

					return glm::vec4(qres.x, qres.y, qres.z, qres.w);
				}
				else
				{
					return glm::mix(keyframes.value[i], keyframes.value[i + 1], alpha);
				}
			}
		}

		return glm::vec4(0);
	}
};

struct AnimationData
{
	std::string name;

	/*
	 *	Samplers only holds raw values : scalars (input time), vectors (output) and how to interpolate between them.
	 *	Animation channels give context about :
	 *		- The node affected by the sampler (target node)
	 *		- The animation path type : how to interpret the sampler output data (is this vec3 output value corresponding to a translation, rotation or scale ?)
	 */
	std::vector<AnimationChannel> channels;

	/*
	 *	Animation samplers hold input/output data and the type of interpolation between two outputs.
	 *	Input/Output data describe a keyframe, where "input" is the keyframe time and "output" is the value of the transformation applied at this time.
	 */	
	std::vector<AnimationSampler> samplers;
};

struct Skin
{
	std::vector<int> jointNodeIndices;
};