#include <Engine/Util/Singleton.hpp>

#include <glm/vec2.hpp>

struct Input : public Singleton<Input>
{
	glm::ivec2 mousePosClient;
};