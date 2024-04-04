#include <Engine/Common.h>

class SampleApp : public App
{
public:
	void init();
	void update(float dt) final override;
	void render();
	void exit();
};

void SampleApp::init()
{
}

void SampleApp::update(float dt)
{
}

void SampleApp::render()
{
}

void SampleApp::exit()
{
}

int main()
{
	SampleApp application;
	application.init();
	application.run_main_loop();
	application.exit();
}
