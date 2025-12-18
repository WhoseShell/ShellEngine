#include "pch.h"
#include "CartoonScene.h"
#include "..\Common\DirectXHelper.h"

using namespace std;
using namespace Engine;
using namespace DirectX;

Engine::CartoonScene::CartoonScene(const std::shared_ptr<DX::DeviceResources>& deviceResources)
	:BaseScene(deviceResources),
	m_degreesPerSecond(45)
{
	m_cartoonRenderer = std::shared_ptr<CartoonRenderer>(new CartoonRenderer(deviceResources, m_mainLoader, m_renderData, m_globalConstantData));
	m_testCB0 = std::shared_ptr<TestConstantBuffer>(new TestConstantBuffer);
	m_testCB1 = std::shared_ptr<TestConstantBuffer>(new TestConstantBuffer);
	m_testCB2 = std::shared_ptr<TestConstantBuffer>(new TestConstantBuffer);
	m_moveController = std::unique_ptr<MoveController>(new MoveController());

}

void Engine::CartoonScene::CreateWindowSizeDependentResources()
{
	auto outputSize = m_deviceResources->GetOutputSize();
	float aspectRatio = outputSize.width / outputSize.height;
	float fovAngleY = 70.0f * XM_PI / 180.0f;

	if (aspectRatio < 1.0f)
	{
		fovAngleY *= 2.0f;
	}


	XMMATRIX perspectiveMatrix = XMMatrixPerspectiveFovRH(
		fovAngleY,
		aspectRatio,
		0.05f,
		5000.0f
	);


	XMFLOAT4X4 orientation = m_deviceResources->GetOrientationTransform3D();
	XMStoreFloat4x4(&m_projection, XMMatrixTranspose(perspectiveMatrix * XMLoadFloat4x4(&orientation)));

	// Register our swap chain panel to get independent input pointers for each pointer type.
}

void Engine::CartoonScene::Init()
{
	m_globalConstantData->LightColor = DirectX::XMFLOAT4(0.8f, 0.95f, 1.0f, 1.0f);

	//initial camera
	eye = XMFLOAT3(0.0f, 2.0f, -1.0f);
	at = XMFLOAT3(0.0f, 0.0f, 20.0f);
	up = XMFLOAT3(0.0f, 1.0f, 0.0f);


	XMVECTOR E = XMLoadFloat3(&eye);
	XMVECTOR AT = XMLoadFloat3(&at);
	XMVECTOR UP = XMLoadFloat3(&up);

	XMStoreFloat4x4(&m_view, XMMatrixTranspose(XMMatrixLookAtRH(E, AT, UP)));
	//SetConstantBuffer
	CreateGlobalConstantBuffer();
	ResetScatterProperty();

	//LoadMesh
	m_mainLoader->m_meshLoader->LoadMesh(L"Assets/Mesh/Sphere.bin", L"sphere", 24);
	m_mainLoader->m_meshLoader->LoadMesh(L"Assets/Mesh/cloth.bin", L"cloth", 12);

	//Load Texture
	m_mainLoader->m_textureLoader->LoadToSRV(L"Assets/Texture/cloth.dds", L"cloth");
	m_mainLoader->m_textureLoader->LoadToSRV(L"Assets/Texture/floor_section1.dds", L"ground");
	m_mainLoader->m_textureLoader->LoadToSRV(L"Assets/Texture/face_BaseColor.dds", L"face");

	//LoadShader

	//Constant Buffer
	//m_testConstantBuffer = std::shared_ptr<ConstantBuffer>(new ConstantBuffer(m_deviceResources->GetD3DDevice(), sizeof(TestConstantBuffer)));

	// Creat Material

	D3D11_CULL_MODE cullMode = D3D11_CULL_NONE;

	CreateMaterial(
		L"clothMat",
		L"CartoonShader",
		L"OpaquePass",
		cullMode,
		100);

	CreateMaterial(
		L"groundMat",
		L"CartoonShader",
		L"OpaquePass",
		cullMode,
		100);

	CreateMaterial(
		L"faceMat",
		L"CartoonShader",
		L"OpaquePass",
		cullMode,
		100);


	//Creat Object
	auto groundTransfrom = std::shared_ptr<Transform>(new Transform);
	groundTransfrom->position = XMFLOAT3(0.0f, 0.0f, 13.0f);
	groundTransfrom->eulerRotation = XMFLOAT3(0.0f, 0.0f, 0.0f);
	groundTransfrom->scale = XMFLOAT3(1.0f, 1.0f, 1.0f);
	auto ground = std::shared_ptr<Object>(new Object);
	AssembObject(ground, L"ground", L"cloth", L"groundMat", groundTransfrom, 0);
	m_renderData->perObject.push_back(ground);

	//face
	auto faceTransfrom = std::shared_ptr<Transform>(new Transform);
	faceTransfrom->position = XMFLOAT3(0.0f, 0.0f, 20.0f);
	faceTransfrom->scale = XMFLOAT3(2.0f, 2.0f, 2.0f);
	auto face = std::shared_ptr<Object>(new Object);
	AssembObject(face, L"face", L"sphere", L"faceMat", faceTransfrom, 0);
	m_renderData->perObject.push_back(face);

	auto faceTransfrom2 = std::shared_ptr<Transform>(new Transform);
	faceTransfrom2->position = XMFLOAT3(0.0f, 0.0f, 4.0f);
	faceTransfrom2->scale = XMFLOAT3(0.2f, 0.2f, 0.2f);
	auto face2 = std::shared_ptr<Object>(new Object);
	AssembObject(face2, L"face2", L"sphere", L"faceMat", faceTransfrom2, 0);
	m_renderData->perObject.push_back(face2);

	auto faceTransfrom3 = std::shared_ptr<Transform>(new Transform);
	faceTransfrom3->position = XMFLOAT3(0.0f, 0.0f, 10.0f);
	faceTransfrom3->scale = XMFLOAT3(0.8f, 0.8f, 0.8f);
	auto face3 = std::shared_ptr<Object>(new Object);
	AssembObject(face3, L"face3", L"sphere", L"faceMat", faceTransfrom3, 0);
	m_renderData->perObject.push_back(face3);



	CreateWindowSizeDependentResources();

	m_cartoonRenderer->SetConstBuffer(m_globalConstantData);
	m_cartoonRenderer->SetRenderData(m_renderData);
	// Register to be notified if the Device is lost or recreated
	//m_deviceResources->RegisterDeviceNotify(this);
}


void Engine::CartoonScene::LoadResource()
{
	//create Pass
	m_mainLoader->m_passLoader->LoadOpaquePass(L"OpaquePass", L"ScatterSkyPS", L"ScatterSkyVS", m_scatterConstantData, m_globalConstantData, m_MVPConstantData, m_renderData);
	//LoadShader
	m_mainLoader->m_shaderLoader->LoadPSandVS(L"Assets/Shader/CartoonVS.cso", L"Assets/Shader/CartoonPS.cso", nullptr, 0, L"CartoonShader");

}

void Engine::CartoonScene::Update(DX::StepTimer const& timer)
{
	// Convert degrees to radians, then convert seconds to rotation angle
	float radiansPerSecond = XMConvertToRadians(m_degreesPerSecond);
	double totalRotation = timer.GetTotalSeconds() * radiansPerSecond;
	float radians = static_cast<float>(fmod(totalRotation, XM_2PI));

	// Update the model matrix of the cube.
	//m_constantBufferData.model = DirectX::XMMatrixTranspose(DirectX::XMMatrixRotationY(radians));
	//// Render or change device based on D3D device state.
	//m_deviceResources->RegisterDeviceNotify(this);

	//����
	m_moveController->MoveCamera(m_view, m_userState, eye, at, up);

	m_cartoonRenderer->Update(timer);
}

void Engine::CartoonScene::Render()
{
	m_cartoonRenderer->Render(m_view, m_projection);

}


void Engine::CartoonScene::Release()
{
	// TODO: Replace this with your content's release methods.
	m_cartoonRenderer->ReleaseDeviceDependentResources();
}

