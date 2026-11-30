#pragma once
#include <cstdint>
#include <span>
#include <vector>
namespace Gallery {
struct SvgIconBitmap {unsigned size{};std::vector<std::uint8_t> rgba;};
// CPU only, no files, scripts, references, GPU or engine access.
// Fits and centers on a transparent square; failure throws before GPU upload.
SvgIconBitmap RasterizeSvgIcon(std::span<const char> bytes,unsigned size=128);
}
