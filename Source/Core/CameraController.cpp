#include "CameraController.h"

#include <glm/gtc/matrix_transform.hpp>

void FlyCameraController::translate(glm::mat4& view, glm::vec3& pos, glm::vec3& target, glm::vec3& up, const glm::vec3& translation)
{
	pos += translation;
	updateView(view, pos, target, up);
}

void FlyCameraController::updateView(glm::mat4& view, glm::vec3& pos, glm::vec3& target, glm::vec3& up)
{
	view = glm::lookAt(pos, pos + target, up);
}


void FlyCameraController::rotate()
{

}
