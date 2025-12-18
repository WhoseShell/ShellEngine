//// THIS CODE AND INFORMATION IS PROVIDED "AS IS" WITHOUT WARRANTY OF
//// ANY KIND, EITHER EXPRESSED OR IMPLIED, INCLUDING BUT NOT LIMITED TO
//// THE IMPLIED WARRANTIES OF MERCHANTABILITY AND/OR FITNESS FOR A
//// PARTICULAR PURPOSE.
////
//// Copyright (c) Microsoft Corporation. All rights reserved

#pragma once

#include <cstdint>
#include <string>
#include <vector>

// A simple reader/writer class that provides support for reading and writing
// files on disk.
class BasicReaderWriter
{
public:
    BasicReaderWriter();
    explicit BasicReaderWriter(const std::wstring& folder);

    std::vector<uint8_t> ReadData(const std::wstring& filename);
    uint32_t WriteData(const std::wstring& filename, const std::vector<uint8_t>& fileData);

private:
    std::wstring m_location;
};
