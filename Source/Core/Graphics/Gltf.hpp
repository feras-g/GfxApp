#pragma once

#include <vector>
#include <span>

#include <glm/glm.hpp>
#include <Core/Graphics/VertexDesc.hpp>
#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/AxisAlignedBoundingBox.h>
#include <Core/Graphics/Triangle.hpp>

/* Forward decls */
struct Node;
struct GltfMesh;
struct Skin;
struct Joint;
struct AnimationData;

struct cgltf_material;
struct cgltf_texture;

class RenderBackend;

enum SceneLoadOption
{
	LOAD_OPTION_NONE,
	LOAD_OPTION_FLIP_Y_COORD	/* When loading the verticex, flip the Y for Vulkan. */
};

class Scene
{
public:
	void createFromFile(RenderBackend& renderBackend, const char* filename, SceneLoadOption loadOptions);

	void drawStaticMeshes(RenderBackend& renderBackend, const DescriptorSet& frameDescriptorSet, const GraphicsPipeline& pipeline, CommandBuffer cmdBuffer);
	void drawSkinnedMeshes(RenderBackend& renderBackend, const DescriptorSet& frameDescriptorSet, const GraphicsPipeline& pipeline, CommandBuffer cmdBuffer);
	void updateSkinnedMeshAnimation(RenderBackend& renderBackend, size_t animationIndex, float time);
	void updateSkinnedMeshJoint(Node& node);

	bool loadFlipY() { return m_FlipY; };
	
	int sceneGlobalAabbIndex = -1;
	void printSceneStats();

	std::vector<int> rootNodeIndices;

	std::vector<Node> nodes;
	std::vector<GltfMesh> meshes;
	std::vector<Joint> joints;
	std::vector<AnimationData> animations;

	std::vector<AABB> aabbs;
	std::vector<Material> materials;
	std::vector<Texture> textures;
	std::vector<Skin> skins;

	std::vector<int> staticMeshList;
	std::vector<int> skinnedMeshList;

	DescriptorSet& getDescriptorSet() { return m_SceneDescriptorSet; }

	glm::mat4 getGlobalMatrix(const Node& node);

protected:
	bool m_FlipY = false;

	std::string m_ModelWorkingDirAbsPath;

	/* Translates and creates cgltf_material/textures to the engine Material/Texture objects */
	void createMaterials(RenderBackend& renderBackend, cgltf_material* cgltfMaterials, size_t cgltfMaterialsCount);
	void createTextures(RenderBackend& renderBackend, cgltf_texture* gltfTextures, uint32_t textureCount);

	/* 
		Create a single "uber" vertex/index buffer holding the whole scene's vertex/index data, 
		so that it is only bound once at draw time.
		Sub-meshes are contiguous sections of this global buffer.
	*/
	Mesh m_SceneGlobalMesh;
	void createSceneGlobalMesh(RenderBackend& renderBackend);

	/* From the materials and textures arrays, create the descriptor set. Must be called after createMaterial/createTextures */
	DescriptorSet m_SceneDescriptorSet;
	void createDescriptorSet(RenderBackend& renderBackend);
	
	/* List of all resources in this model */
	DescriptorSet m_BindlesssTexturesDescriptorSet;

	/* Material used when the created mesh doesn't have materials */
	Material m_DefaultMaterial;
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

	glm::mat4 worldMatrix = glm::identity<glm::mat4>(); /* Additional world matrix for this primitive only. Different from the world matrix of the whole mesh. */

	struct PushConstant
	{
		glm::mat4 worldMatrix;
		glm::vec4 debugColor;
		uint32_t materialId;
	};

	static inline PushConstantRange pushConstantRange
	{
		0, sizeof(PushConstant), (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT)
	};

	int aabbIndex = -1;
};

struct Node
{
	std::string name = "?";
	int parentNodeIndex = -1;
	int nodeIndex = -1;
	int meshIndex = -1;
	int jointIndex = -1;
	int skinIndex = -1;

	std::vector<int> childNodesIndices;

	/* Joint */
	glm::mat4 inverseBindMatrix = glm::identity<glm::mat4>();	/* The matrix transforming geometry from object space to joint space */

	glm::vec3 translation = glm::vec3(0);
	glm::quat rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
	glm::vec3 scale = glm::vec3(1);
	glm::mat4 localMatrix = glm::identity<glm::mat4>();

	glm::mat4 getLocalMatrix() const
	{
		return glm::translate(glm::mat4(1.0f), translation) * glm::mat4(rotation) * glm::scale(glm::mat4(1.0f), scale) * localMatrix;
	}
};

struct GltfMesh
{
	std::vector<GltfMeshPrimitive> primitives;
	glm::mat4 worldMatrix = glm::identity<glm::mat4>();
	bool isASkinnedMesh = false;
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
	std::vector<int> jointNodesIndices;
};