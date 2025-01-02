#pragma once

/*
	Contains type definitions for different light sources
*/

enum class LightType
{
	DIRECTIONAL,
	POINT,
};

struct DirectionalLight
{
	glm::vec3 direction;
	glm::vec3 color;
};

struct PointLight
{
	glm::vec3 position;
	float radius;
	glm::vec3 color;
};