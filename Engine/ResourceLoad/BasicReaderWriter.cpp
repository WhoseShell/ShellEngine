//// THIS CODE AND INFORMATION IS PROVIDED "AS IS" WITHOUT WARRANTY OF
//// ANY KIND, EITHER EXPRESSED OR IMPLIED, INCLUDING BUT NOT LIMITED TO
//// THE IMPLIED WARRANTIES OF MERCHANTABILITY AND/OR FITNESS FOR A
//// PARTICULAR PURPOSE.
////
//// Copyright (c) Microsoft Corporation. All rights reserved

#include "pch.h"
#include "BasicReaderWriter.h"

#include <filesystem>
#include <fstream>

using namespace std;

BasicReaderWriter::BasicReaderWriter()
    : m_location()
{
}

BasicReaderWriter::BasicReaderWriter(const wstring& folder)
    : m_location(folder)
{
}

vector<uint8_t> BasicReaderWriter::ReadData(const wstring& filename)
{
    filesystem::path path = m_location.empty() ? filesystem::path(filename) : filesystem::path(m_location) / filename;

    std::ifstream file(path, ios::in | ios::binary | ios::ate);
    if (!file)
    {
        throw std::runtime_error("Failed to open file.");
    }

    auto fileSize = file.tellg();
    if (fileSize <= 0)
    {
        return {};
    }

    vector<uint8_t> data(static_cast<size_t>(fileSize));
    file.seekg(0, ios::beg);
    file.read(reinterpret_cast<char*>(data.data()), fileSize);
    return data;
}

uint32_t BasicReaderWriter::WriteData(const wstring& filename, const vector<uint8_t>& fileData)
{
    filesystem::path path = m_location.empty() ? filesystem::path(filename) : filesystem::path(m_location) / filename;
    std::ofstream file(path, ios::out | ios::binary | ios::trunc);
    if (!file)
    {
        throw std::runtime_error("Failed to open file for write.");
    }

    file.write(reinterpret_cast<const char*>(fileData.data()), static_cast<std::streamsize>(fileData.size()));
    return static_cast<uint32_t>(fileData.size());
}
