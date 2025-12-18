#include "pch.h"
#include "BaseLoader.h"
#include <fstream>

using namespace DX;
using namespace Microsoft::WRL;

BaseLoader::BaseLoader(const Microsoft::WRL::ComPtr<ID3D11Device3>& d3dDevice)
{
	m_d3dDevice = d3dDevice;
}

std::vector<uint8_t> BaseLoader::ReadData(const std::wstring& filename)
{
	std::ifstream file(filename, std::ios::in | std::ios::binary | std::ios::ate);
	if (!file)
	{
		throw std::runtime_error("Failed to open file");
	}

	auto fileSize = file.tellg();
	std::vector<uint8_t> fileData(static_cast<size_t>(fileSize));

	file.seekg(0, std::ios::beg);
	file.read(reinterpret_cast<char*>(fileData.data()), fileSize);

	return fileData;
}
