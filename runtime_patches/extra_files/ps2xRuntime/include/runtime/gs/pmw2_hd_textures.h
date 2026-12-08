#pragma once

#include <cstdint>
#include <vector>

namespace pmw2_hd_tex
{
    struct HdImageData
    {
        uint32_t width = 0;
        uint32_t height = 0;
        std::vector<uint8_t> rgba;
    };

    // Deterministic 64-bit FNV-1a hash over decoded RGBA8 pixels + logical dimensions.
    // Content-based hashing ensures HD replacements match regardless of dynamic PS2 VRAM TBP0 layout.
    uint64_t computeTextureHash(const uint8_t *rgba, uint32_t width, uint32_t height);

    // Scans ./mods/textures/hd/ recursively for pmw2_<W>x<H>_<HASH16>.png (or <HASH16>.png) files.
    // Safe to call multiple times (re-indexes on demand).
    void initialize();

    // Stops async dump worker cleanly on shutdown.
    void shutdown();

    // Returns true if an HD replacement exists for this hash and fills outImg with RGBA8 pixels.
    // O(1) lookup in memory when no replacement exists (zero disk I/O on miss).
    bool tryLoadReplacement(uint64_t hash, HdImageData &outImg);

    // Queues a unique texture to be dumped asynchronously to ./mods/textures/dump/pmw2_<W>x<H>_<HASH16>.png.
    void enqueueDump(uint64_t hash, uint32_t width, uint32_t height, const uint8_t *rgba);

    // Diagnostics for overlay / logging
    size_t indexedReplacementCount();
    size_t loadedReplacementCount();
    size_t dumpedTextureCount();
}
