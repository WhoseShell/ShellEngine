#include "pch.h"
#include "App.h"

using namespace Engine;

namespace
{
	LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
	{
		App* app = reinterpret_cast<App*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
		switch (uMsg)
		{
		case WM_DESTROY:
			PostQuitMessage(0);
			return 0;
		case WM_SIZE:
			if (app && app->m_deviceResources)
			{
				int width = LOWORD(lParam);
				int height = HIWORD(lParam);
				app->m_deviceResources->SetLogicalSize(static_cast<float>(width), static_cast<float>(height));
				if (app->m_main)
				{
					app->m_main->CreateWindowSizeDependentResources();
				}
			}
			break;
		default:
			break;
		}
		return DefWindowProc(hwnd, uMsg, wParam, lParam);
	}
}

App::App() : m_window(nullptr)
{
}

bool App::InitializeWindow(HINSTANCE hInstance, int nCmdShow)
{
	const wchar_t CLASS_NAME[] = L"EngineWindowClass";

	WNDCLASS wc{};
	wc.lpfnWndProc = WindowProc;
	wc.hInstance = hInstance;
	wc.lpszClassName = CLASS_NAME;
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

	RegisterClass(&wc);

	RECT rect{ 0,0,1280,720 };
	AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);

	m_window = CreateWindowEx(
		0,
		CLASS_NAME,
		L"Engine",
		WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT,
		rect.right - rect.left,
		rect.bottom - rect.top,
		nullptr,
		nullptr,
		hInstance,
		nullptr);

	if (!m_window)
	{
		return false;
	}

	SetWindowLongPtr(m_window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
	ShowWindow(m_window, nCmdShow);
	return true;
}

void App::ProcessInput(MSG& msg)
{
	switch (msg.message)
	{
	case WM_KEYDOWN:
		m_userState->OnKeyDown(msg.wParam);
		break;
	case WM_KEYUP:
		m_userState->OnKeyUp(msg.wParam);
		break;
	case WM_MOUSEMOVE:
	{
		static POINT lastPos = { 0,0 };
		POINT current{ GET_X_LPARAM(msg.lParam), GET_Y_LPARAM(msg.lParam) };
		m_userState->OnMouseMoved(current.x - lastPos.x, current.y - lastPos.y);
		lastPos = current;
		break;
	}
	default:
		break;
	}
}

int App::Run(HINSTANCE hInstance, int nCmdShow)
{
	if (!InitializeWindow(hInstance, nCmdShow))
	{
		return -1;
	}

	RECT rect;
	GetClientRect(m_window, &rect);
	m_deviceResources = std::make_shared<DX::DeviceResources>();
	m_deviceResources->SetWindow(m_window, rect.right - rect.left, rect.bottom - rect.top);

	m_main = std::make_unique<EngineMain>(m_deviceResources);
	m_userState = m_main->GetUserState();

	MSG msg{};
	bool running = true;
	while (running)
	{
		while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			if (msg.message == WM_QUIT)
			{
				running = false;
				break;
			}
			ProcessInput(msg);
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

		m_main->Update();
		if (m_main->Render())
		{
			m_deviceResources->Present();
		}
	}

	return static_cast<int>(msg.wParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow)
{
	App app;
	return app.Run(hInstance, nCmdShow);
}
