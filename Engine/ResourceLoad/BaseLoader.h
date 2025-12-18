#pragma once

#include <string>
#include <vector>

namespace DX 
{
	class BaseLoader
	{
	public:
		BaseLoader(const Microsoft::WRL::ComPtr<ID3D11Device3>& d3dDevice);

	protected:
		Microsoft::WRL::ComPtr<ID3D11Device3> m_d3dDevice;

		std::vector<uint8_t> ReadData(const std::wstring& filename);
	};


}
