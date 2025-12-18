#include "pch.h"
#include "UserState.h"
using namespace DirectX;
using namespace std;
using namespace Engine;
UserState::UserState() :
	m_forward(false), 
	m_back(false), 
	m_left(false), 
	m_right(false),
	m_up(false),
	m_down(false)
{}

void UserState::OnKeyDown(WPARAM key)
{
	// Figure out the command from the keyboard.
	if (key == 'W')
		m_forward = true;
	if (key == 'S')
		m_back = true;
	if (key == 'A')
		m_left = true;
	if (key == 'D')
		m_right = true;
	if (key == 'Q')
		m_down = true;
	if (key == 'E')
		m_up = true;
}

void UserState::OnKeyUp(WPARAM key)
{
	// Figure out the command from the keyboard.
	if (key == 'W')
		m_forward = false;
	if (key == 'S')
		m_back = false;
	if (key == 'A')
		m_left = false;
	if (key == 'D')
		m_right = false;
	if (key == 'Q')
		m_down = false;
	if (key == 'E')
		m_up = false;
}

void Engine::UserState::OnMouseMoved(LONG dx, LONG dy)
{
	last_touch = current_touch;
	current_touch.x = static_cast<float>(dx);
	current_touch.y = static_cast<float>(dy);
}

bool UserState::getForward()
{
	return m_forward;
}

bool UserState::getBack()
{
	return m_back;
}

bool UserState::getLeft()
{
	return m_left;
}

bool UserState::getRight()
{
	return m_right;
}

bool Engine::UserState::getUp()
{
	return m_up;
}

bool Engine::UserState::getDown()
{
	return m_down;
}
