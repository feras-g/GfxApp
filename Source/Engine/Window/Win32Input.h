#pragma once

#include <Engine/Window/Input.h>
#include <Windowsx.h>
#include <ShellScalingApi.h>

class Win32Input : public Input
{
public:
	void init();
	LRESULT CALLBACK WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
};