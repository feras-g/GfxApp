#include <Engine/Core/App.h>

class SampleGfxApp : public App
{
public:
	virtual void init() override;
	virtual void update(float t, float dt) override;
	virtual void render() override;
	virtual void exit() override;
};

int main()
{
    SampleGfxApp application("SampleGfxApp", 1280u, 720u);
	application.init();
	application.run();
	application.exit();
}