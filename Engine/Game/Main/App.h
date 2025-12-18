#pragma once

#include "EngineMain.h"

namespace Engine
{
	class App
	{
	public:
    App();
    int Run(HINSTANCE hInstance, int nCmdShow);

private:
    friend LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    bool InitializeWindow(HINSTANCE hInstance, int nCmdShow);
    void ProcessInput(MSG& msg);

		HWND m_window;
		std::shared_ptr<DX::DeviceResources> m_deviceResources;
		std::unique_ptr<EngineMain> m_main;
		std::shared_ptr<UserState> m_userState;
	};
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow);
