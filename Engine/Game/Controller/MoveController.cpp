#include "pch.h"
#include "MoveController.h"

using namespace Engine;
using namespace std;
using namespace DirectX;

Engine::MoveController::MoveController() : moveRate(0.1f), rotateRate(0.02f)
{
}

void Engine::MoveController::MoveCamera(XMFLOAT4X4& view, const std::shared_ptr<UserState>& userState, XMFLOAT3& eyePosition, XMFLOAT3& lookPosition, XMFLOAT3& up)
{
    XMVECTOR forwardDir = (XMVector3Normalize(XMLoadFloat3(&lookPosition) - XMLoadFloat3(&eyePosition)));
    XMStoreFloat3(&lookPosition, XMLoadFloat3(&eyePosition) + forwardDir);

    float xChange = userState->current_touch.x * rotateRate;
    float yChange = userState->current_touch.y * rotateRate;

    if (xChange != 0 || yChange != 0)
    {
        forwardDir = XMVector3Transform(forwardDir, (DirectX::XMMatrixRotationY(-xChange)));
        forwardDir = XMVector3Transform(forwardDir, (DirectX::XMMatrixRotationX(yChange)));

        forwardDir = XMVector3Normalize(forwardDir);
        XMStoreFloat3(&lookPosition, XMLoadFloat3(&eyePosition) + forwardDir);

        userState->current_touch.x = userState->current_touch.y = 0;
    }
    if (userState->getForward())
    {
        XMStoreFloat3(&lookPosition, XMLoadFloat3(&lookPosition) + forwardDir * moveRate);
        XMStoreFloat3(&eyePosition, XMLoadFloat3(&eyePosition) + forwardDir * moveRate);
    };
    if (userState->getBack())
    {
        XMStoreFloat3(&lookPosition, XMLoadFloat3(&lookPosition) - forwardDir * moveRate);
        XMStoreFloat3(&eyePosition, XMLoadFloat3(&eyePosition) - forwardDir * moveRate);
    };
    if (userState->getLeft())
    {
        XMVECTOR yAxis = { 0.0f, 1.0f, 0.0f };
        XMStoreFloat3(&lookPosition, XMLoadFloat3(&lookPosition) - XMVector3Normalize(XMVector3Cross(forwardDir, yAxis)) * moveRate);
        XMStoreFloat3(&eyePosition, XMLoadFloat3(&eyePosition) - XMVector3Normalize(XMVector3Cross(forwardDir, yAxis)) * moveRate);
    };
    if (userState->getRight())
    {
        XMVECTOR yAxis = { 0.0f, 1.0f, 0.0f };
        XMStoreFloat3(&lookPosition, XMLoadFloat3(&lookPosition) + XMVector3Normalize(XMVector3Cross(forwardDir, yAxis)) * moveRate);
        XMStoreFloat3(&eyePosition, XMLoadFloat3(&eyePosition) + XMVector3Normalize(XMVector3Cross(forwardDir, yAxis)) * moveRate);
    };
    if (userState->getUp())
    {
        eyePosition.y += moveRate;
        lookPosition.y += moveRate;
    };
    if (userState->getDown())
    {
        eyePosition.y -= moveRate;
        lookPosition.y -= moveRate;
    };

    XMStoreFloat4x4(&view, XMMatrixLookAtRH(XMLoadFloat3(&eyePosition), XMLoadFloat3(&lookPosition), XMLoadFloat3(&up)));
}

void Engine::MoveController::MoveCamera(XMFLOAT4X4& view, const std::shared_ptr<UserState>& userState)
{
    if (userState->getForward())
    {
        view._43 += 0.1f;
    };
    if (userState->getBack())
    {
        view._43 -= 0.1f;
    };
    if (userState->getLeft())
    {
        view._41 += 0.1f;
    };
    if (userState->getRight())
    {
        view._41 -= 0.1f;
    };
}
