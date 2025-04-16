#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

static constexpr float M_PI = 3.141592;
static constexpr float M_PI_TIMES_2 = 6.283185;
static constexpr float M_PI_OVER_2 = 1.570796;

class ICameraController
{
public:
	virtual void moveForward(float amount);
	virtual void moveRight(float amount);
	virtual void moveUp(float amount);

	void setPosition(glm::vec3 position);
	void setTarget(glm::vec3 target);
	void setUpVector(glm::vec3 up);


	glm::vec3 const& getPosition() const;
	glm::vec3 const& getTarget() const;
	glm::vec3 const& getUpVector() const;

	constexpr bool isUpdated() const;

protected:
	bool m_bIsUpdated = false;

	glm::vec3 m_Position{ 0.0f, 0.0f, 1.0f };
	glm::vec3 m_Target{ 0.0f, 0.0f, 1.0f };

	glm::vec3 m_ForwardVec{ 0.0f, 0.0f, -1.0f };
	glm::vec3 m_RightVec{ 1.0f, 0.0f, 0.0f };
	glm::vec3 m_UpVec{ 0.0f, 1.0f, 0.0f };
};