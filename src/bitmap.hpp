#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "ttpf.h"
#include <cstdio>
#include <filesystem>

namespace vp {
namespace fs = std::filesystem;

// 0.3.4 takes a file path. The game's unmodified, opaque 2:1 cards can be
// passed to WIC as a top-down BGRA bitmap. Never publish a partial file.
inline bool savePicture(const fs::path& path, const ttpf::Picture& pic) {
    if (pic.width <= 0 || pic.height <= 0 || pic.width > 2048 || pic.width != pic.height * 2 ||
        pic.bgra.size() != static_cast<size_t>(pic.width) * pic.height) return false;
    BITMAPINFOHEADER info{};
    info.biSize = sizeof(info);
    info.biWidth = pic.width;
    info.biHeight = -pic.height;
    info.biPlanes = 1;
    info.biBitCount = 32;
    info.biSizeImage = static_cast<DWORD>(pic.bgra.size() * sizeof(uint32_t));
    BITMAPFILEHEADER file{};
    file.bfType = 0x4d42;
    file.bfOffBits = sizeof(file) + sizeof(info);
    file.bfSize = file.bfOffBits + info.biSizeImage;
    const auto temp = path.wstring() + L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, temp.c_str(), L"wbx") || !fp) return false;
    const bool ok = fwrite(&file, sizeof(file), 1, fp) == 1 &&
                    fwrite(&info, sizeof(info), 1, fp) == 1 &&
                    fwrite(pic.bgra.data(), info.biSizeImage, 1, fp) == 1;
    if (fclose(fp) == 0 && ok && MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
    DeleteFileW(temp.c_str());
    return false;
}
} // namespace vp
