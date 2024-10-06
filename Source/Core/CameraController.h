#pragma once

#include <glm/glm.hpp>

class ICameraController
{
public:
	/* 
		Translates the camera position by a given offset and returns the view matrix.

		@param view[out] The resulting view matrix
		@param pos[in, out] The camera position
		@param target[in, out] The camera target
		@param up[in, out] The camera up axis
		@param offset[in]	 The camera translation offset
		
		return void
	*/
	virtual void translate(glm::mat4& view, glm::vec3& pos, glm::vec3& target, glm::vec3& up, const glm::vec3& offset) = 0;
	virtual void updateView(glm::mat4& view, glm::vec3& pos, glm::vec3& target, glm::vec3& up) = 0;
	virtual void rotate() = 0;
};

class FlyCameraController : public ICameraController
{
public:
	virtual void translate(glm::mat4& view, glm::vec3& pos, glm::vec3& target, glm::vec3& up, const glm::vec3& translation) final override;
	virtual void updateView(glm::mat4& view, glm::vec3& pos, glm::vec3& target, glm::vec3& up) final override;
	virtual void rotate() override;
};