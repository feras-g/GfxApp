#pragma once

class Input
{
public:
	static Input& getInstance()
	{
		if (p_input == nullptr)
		{
			p_input = new Input;
			return *p_input;
		}

		return *p_input;
	}

	void init();
	void handleEvents();
protected:
	static inline Input* p_input;
};