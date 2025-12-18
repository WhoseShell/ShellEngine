#pragma once
#include "Common\DirectXHelper.h"

using namespace DirectX;
namespace Engine
{
	class UserState
	{
	public:
		UserState();

		void OnKeyDown(WPARAM key);
		void OnKeyUp(WPARAM key);
		void OnMouseMoved(LONG dx, LONG dy);

		bool getForward();
		bool getBack();
		bool getLeft();
		bool getRight();
		bool getUp();
		bool getDown();

		XMFLOAT2 last_touch;
		XMFLOAT2 current_touch;

	private:
		bool m_forward;
		bool m_back;
		bool m_left;
		bool m_right;
		bool m_up;
		bool m_down;
	};
}
