//// THIS CODE AND INFORMATION IS PROVIDED "AS IS" WITHOUT WARRANTY OF
//// ANY KIND, EITHER EXPRESSED OR IMPLIED, INCLUDING BUT NOT LIMITED TO
//// THE IMPLIED WARRANTIES OF MERCHANTABILITY AND/OR FITNESS FOR A
//// PARTICULAR PURPOSE.
////
//// Copyright (c) Microsoft Corporation. All rights reserved

#include "pch.h"
#include "BasicLoader.h"
#include "BasicShapes.h"
#include "DDSTextureLoader.h"
#include "Common\\DirectXHelper.h"
#include <algorithm>
#include <filesystem>
#include <memory>

using namespace Microsoft::WRL;
using namespace std;
using byte = uint8_t;

BasicLoader::BasicLoader(_In_ ID3D11Device* d3dDevice, _In_opt_ IWICImagingFactory2* wicFactory) :
    m_d3dDevice(d3dDevice),
    m_wicFactory(wicFactory),
    m_basicReaderWriter()
{
}

template <class DeviceChildType>
inline void BasicLoader::SetDebugName(_In_ DeviceChildType* object, _In_ const std::wstring& name)
{
#if defined(_DEBUG)
    if (!object)
    {
        return;
    }

    char nameString[1024]{};
    int nameStringLength = WideCharToMultiByte(
        CP_ACP,
        0,
        name.c_str(),
        -1,
        nameString,
        1024,
        nullptr,
        nullptr);

    const char* finalName = nameString;
    int finalLength = nameStringLength;
    char defaultNameString[] = "BasicLoaderObject";
    if (nameStringLength == 0)
    {
        finalName = defaultNameString;
        finalLength = static_cast<int>(strlen(defaultNameString));
    }

    DX::ThrowIfFailed(
        object->SetPrivateData(
            WKPDID_D3DDebugObjectName,
            finalLength - 1,
            finalName));
#endif
}

std::wstring BasicLoader::GetExtension(_In_ const std::wstring& filename)
{
    std::filesystem::path path(filename);
    auto ext = path.extension().wstring();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
    if (!ext.empty() && ext.front() == L'.')
    {
        ext.erase(ext.begin());
    }
    return ext;
}

void BasicLoader::CreateTexture(
    _In_ bool decodeAsDDS,
    _In_reads_bytes_(dataSize) byte* data,
    _In_ uint32 dataSize,
    _Out_opt_ ID3D11Texture2D** texture,
    _Out_opt_ ID3D11ShaderResourceView** textureView,
    _In_opt_ const std::wstring& debugName)
{
    ComPtr<ID3D11ShaderResourceView> shaderResourceView;
    ComPtr<ID3D11Texture2D> texture2D;

    if (decodeAsDDS)
    {
        ComPtr<ID3D11Resource> resource;

        if (textureView == nullptr)
        {
            CreateDDSTextureFromMemory(
                m_d3dDevice.Get(),
                data,
                dataSize,
                &resource,
                nullptr);
        }
        else
        {
            CreateDDSTextureFromMemory(
                m_d3dDevice.Get(),
                data,
                dataSize,
                &resource,
                &shaderResourceView);
        }

        DX::ThrowIfFailed(resource.As(&texture2D));
    }
    else
    {
        if (m_wicFactory.Get() == nullptr)
        {
            DX::ThrowIfFailed(
                CoCreateInstance(
                    CLSID_WICImagingFactory,
                    nullptr,
                    CLSCTX_INPROC_SERVER,
                    IID_PPV_ARGS(&m_wicFactory)));
        }

        ComPtr<IWICStream> stream;
        DX::ThrowIfFailed(m_wicFactory->CreateStream(&stream));

        DX::ThrowIfFailed(stream->InitializeFromMemory(data, dataSize));

        ComPtr<IWICBitmapDecoder> bitmapDecoder;
        DX::ThrowIfFailed(
            m_wicFactory->CreateDecoderFromStream(
                stream.Get(),
                nullptr,
                WICDecodeMetadataCacheOnDemand,
                &bitmapDecoder));

        ComPtr<IWICBitmapFrameDecode> bitmapFrame;
        DX::ThrowIfFailed(bitmapDecoder->GetFrame(0, &bitmapFrame));

        ComPtr<IWICFormatConverter> formatConverter;
        DX::ThrowIfFailed(m_wicFactory->CreateFormatConverter(&formatConverter));

        DX::ThrowIfFailed(
            formatConverter->Initialize(
                bitmapFrame.Get(),
                GUID_WICPixelFormat32bppPBGRA,
                WICBitmapDitherTypeNone,
                nullptr,
                0.0,
                WICBitmapPaletteTypeCustom));

        UINT width;
        UINT height;
        DX::ThrowIfFailed(formatConverter->GetSize(&width, &height));

        D3D11_TEXTURE2D_DESC desc = {};
        desc.Width = width;
        desc.Height = height;
        desc.MipLevels = desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

        uint32 rowPitch = width * 4;
        uint32 imageSize = rowPitch * height;

        std::unique_ptr<byte[]> decodedData(new byte[imageSize]);
        DX::ThrowIfFailed(
            formatConverter->CopyPixels(
                nullptr,
                rowPitch,
                imageSize,
                decodedData.get()));

        D3D11_SUBRESOURCE_DATA initData = {};
        initData.pSysMem = decodedData.get();
        initData.SysMemPitch = rowPitch;

        DX::ThrowIfFailed(
            m_d3dDevice->CreateTexture2D(&desc, &initData, &texture2D));

        if (textureView != nullptr)
        {
            D3D11_SHADER_RESOURCE_VIEW_DESC viewDesc = {};
            viewDesc.Format = desc.Format;
            viewDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
            viewDesc.Texture2D.MostDetailedMip = 0;
            viewDesc.Texture2D.MipLevels = 1;
            DX::ThrowIfFailed(
                m_d3dDevice->CreateShaderResourceView(texture2D.Get(), &viewDesc, &shaderResourceView));
        }
    }

    if (texture != nullptr)
    {
        *texture = texture2D.Detach();
        SetDebugName(*texture, debugName);
    }

    if (textureView != nullptr)
    {
        *textureView = shaderResourceView.Detach();
        SetDebugName(*textureView, debugName + L"_TextureView");
    }
}

void BasicLoader::CreateInputLayout(
    _In_reads_bytes_(bytecodeSize) byte* bytecode,
    _In_ uint32 bytecodeSize,
    _In_reads_opt_(layoutDescNumElements) D3D11_INPUT_ELEMENT_DESC* layoutDesc,
    _In_ uint32 layoutDescNumElements,
    _Out_ ID3D11InputLayout** layout)
{
    if (layoutDesc == nullptr)
    {
        // If no input layout is specified, use the BasicVertex layout.
        const D3D11_INPUT_ELEMENT_DESC basicVertexLayoutDesc[] =
        {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,  D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        };

        DX::ThrowIfFailed(
            m_d3dDevice->CreateInputLayout(
                basicVertexLayoutDesc,
                ARRAYSIZE(basicVertexLayoutDesc),
                bytecode,
                bytecodeSize,
                layout));
    }
    else
    {
        DX::ThrowIfFailed(
            m_d3dDevice->CreateInputLayout(
                layoutDesc,
                layoutDescNumElements,
                bytecode,
                bytecodeSize,
                layout));
    }
}

void BasicLoader::CreateMesh(
    _In_ byte* meshData,
    _Out_ ID3D11Buffer** vertexBuffer,
    _Out_ ID3D11Buffer** indexBuffer,
    _Out_opt_ uint32* vertexCount,
    _Out_opt_ uint32* indexCount,
    _In_opt_ const std::wstring& debugName)
{
    BasicMeshData mesh = BasicShapes::ReadData(meshData);

    *vertexBuffer = mesh.vertexBuffer.Detach();
    if (vertexCount != nullptr)
    {
        *vertexCount = mesh.vertexCount;
    }
    SetDebugName(*vertexBuffer, debugName + L"_VertexBuffer");

    *indexBuffer = mesh.indexBuffer.Detach();
    if (indexCount != nullptr)
    {
        *indexCount = mesh.indexCount;
    }
    SetDebugName(*indexBuffer, debugName + L"_IndexBuffer");
}

void BasicLoader::LoadTexture(_In_ const std::wstring& filename, _Out_opt_ ID3D11Texture2D** texture, _Out_opt_ ID3D11ShaderResourceView** textureView)
{
    auto textureData = m_basicReaderWriter.ReadData(filename);
    CreateTexture(GetExtension(filename) == L"dds", textureData.data(), static_cast<uint32>(textureData.size()), texture, textureView, filename);
}

void BasicLoader::LoadShader(
    _In_ const std::wstring& filename,
    _In_reads_opt_(layoutDescNumElements) D3D11_INPUT_ELEMENT_DESC layoutDesc[],
    _In_ uint32 layoutDescNumElements,
    _Out_ ID3D11VertexShader** shader,
    _Out_opt_ ID3D11InputLayout** layout)
{
    auto bytecode = m_basicReaderWriter.ReadData(filename);
    DX::ThrowIfFailed(
        m_d3dDevice->CreateVertexShader(
            bytecode.data(),
            bytecode.size(),
            nullptr,
            shader));
    if (layout != nullptr)
    {
        CreateInputLayout(bytecode.data(), static_cast<uint32>(bytecode.size()), layoutDesc, layoutDescNumElements, layout);
    }
    SetDebugName(*shader, filename);
}

void BasicLoader::LoadShader(_In_ const std::wstring& filename, _Out_ ID3D11PixelShader** shader)
{
    auto bytecode = m_basicReaderWriter.ReadData(filename);
    DX::ThrowIfFailed(
        m_d3dDevice->CreatePixelShader(
            bytecode.data(),
            bytecode.size(),
            nullptr,
            shader));
    SetDebugName(*shader, filename);
}

void BasicLoader::LoadShader(_In_ const std::wstring& filename, _Out_ ID3D11ComputeShader** shader)
{
    auto bytecode = m_basicReaderWriter.ReadData(filename);
    DX::ThrowIfFailed(
        m_d3dDevice->CreateComputeShader(
            bytecode.data(),
            bytecode.size(),
            nullptr,
            shader));
    SetDebugName(*shader, filename);
}

void BasicLoader::LoadShader(_In_ const std::wstring& filename, _Out_ ID3D11GeometryShader** shader)
{
    auto bytecode = m_basicReaderWriter.ReadData(filename);
    DX::ThrowIfFailed(
        m_d3dDevice->CreateGeometryShader(
            bytecode.data(),
            bytecode.size(),
            nullptr,
            shader));
    SetDebugName(*shader, filename);
}

void BasicLoader::LoadShader(
    _In_ const std::wstring& filename,
    _In_reads_opt_(numEntries) const D3D11_SO_DECLARATION_ENTRY* streamOutDeclaration,
    _In_ uint32 numEntries,
    _In_reads_opt_(numStrides) const uint32* bufferStrides,
    _In_ uint32 numStrides,
    _In_ uint32 rasterizedStream,
    _Out_ ID3D11GeometryShader** shader)
{
    auto bytecode = m_basicReaderWriter.ReadData(filename);
    DX::ThrowIfFailed(
        m_d3dDevice->CreateGeometryShaderWithStreamOutput(
            bytecode.data(),
            bytecode.size(),
            streamOutDeclaration,
            numEntries,
            bufferStrides,
            numStrides,
            rasterizedStream,
            nullptr,
            shader));
    SetDebugName(*shader, filename);
}

void BasicLoader::LoadShader(_In_ const std::wstring& filename, _Out_ ID3D11HullShader** shader)
{
    auto bytecode = m_basicReaderWriter.ReadData(filename);
    DX::ThrowIfFailed(
        m_d3dDevice->CreateHullShader(
            bytecode.data(),
            bytecode.size(),
            nullptr,
            shader));
    SetDebugName(*shader, filename);
}

void BasicLoader::LoadShader(_In_ const std::wstring& filename, _Out_ ID3D11DomainShader** shader)
{
    auto bytecode = m_basicReaderWriter.ReadData(filename);
    DX::ThrowIfFailed(
        m_d3dDevice->CreateDomainShader(
            bytecode.data(),
            bytecode.size(),
            nullptr,
            shader));
    SetDebugName(*shader, filename);
}

void BasicLoader::LoadMesh(
    _In_ const std::wstring& filename,
    _Out_ ID3D11Buffer** vertexBuffer,
    _Out_ ID3D11Buffer** indexBuffer,
    _Out_opt_ uint32* vertexCount,
    _Out_opt_ uint32* indexCount)
{
    auto meshData = m_basicReaderWriter.ReadData(filename);
    CreateMesh(meshData.data(), vertexBuffer, indexBuffer, vertexCount, indexCount, filename);
}
