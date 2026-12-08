#include "runtime/gs/pmw2_hd_textures.h"

#include "raylib.h"

#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <filesystem>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>

namespace pmw2_hd_tex
{
    namespace
    {
        struct DumpJob
        {
            uint64_t hash = 0;
            uint32_t width = 0;
            uint32_t height = 0;
            std::vector<uint8_t> rgba;
        };

        std::mutex g_mutex;
        bool g_initialized = false;
        std::filesystem::path g_hdDir;
        std::filesystem::path g_dumpDir;

        // hash -> file path on disk (populated at startup)
        std::unordered_map<uint64_t, std::filesystem::path> g_index;
        // hash -> decoded RGBA8 cache (bounded LRU/size cap so repeated level reloads are instant)
        std::unordered_map<uint64_t, HdImageData> g_ramCache;
        std::unordered_set<uint64_t> g_dumpedHashes;

        std::atomic<size_t> g_loadedCount{0u};
        std::atomic<size_t> g_dumpedCount{0u};

        // Async dump worker
        std::mutex g_dumpMutex;
        std::condition_variable g_dumpCv;
        std::deque<DumpJob> g_dumpQueue;
        std::thread g_dumpThread;
        bool g_dumpStop = false;
        bool g_dumpDirCreated = false;

        bool parseHashFromFilename(const std::string &stem, uint64_t &outHash)
        {
            // Accepts either:
            //   pmw2_128x128_0123456789abcdef
            //   0123456789abcdef
            //   <anything>_0123456789abcdef
            size_t pos = stem.rfind('_');
            const std::string hexPart = (pos != std::string::npos) ? stem.substr(pos + 1) : stem;
            if (hexPart.size() != 16u)
                return false;
            uint64_t val = 0u;
            for (char c : hexPart)
            {
                uint64_t nibble = 0u;
                if (c >= '0' && c <= '9')
                    nibble = static_cast<uint64_t>(c - '0');
                else if (c >= 'a' && c <= 'f')
                    nibble = static_cast<uint64_t>(10 + (c - 'a'));
                else if (c >= 'A' && c <= 'F')
                    nibble = static_cast<uint64_t>(10 + (c - 'A'));
                else
                    return false;
                val = (val << 4) | nibble;
            }
            outHash = val;
            return true;
        }

        void dumpWorkerLoop()
        {
            while (true)
            {
                DumpJob job{};
                {
                    std::unique_lock<std::mutex> lock(g_dumpMutex);
                    g_dumpCv.wait(lock, []() { return g_dumpStop || !g_dumpQueue.empty(); });
                    if (g_dumpStop && g_dumpQueue.empty())
                        break;
                    job = std::move(g_dumpQueue.front());
                    g_dumpQueue.pop_front();
                }

                if (!g_dumpDirCreated)
                {
                    std::error_code ec;
                    std::filesystem::create_directories(g_dumpDir, ec);
                    g_dumpDirCreated = true;
                }

                char nameBuf[96];
                std::snprintf(nameBuf, sizeof(nameBuf), "pmw2_%ux%u_%016llx.png",
                              job.width, job.height, static_cast<unsigned long long>(job.hash));
                const std::filesystem::path outPath = g_dumpDir / nameBuf;
                if (std::filesystem::exists(outPath))
                    continue;

                Image img{};
                img.data = job.rgba.data();
                img.width = static_cast<int>(job.width);
                img.height = static_cast<int>(job.height);
                img.mipmaps = 1;
                img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
                if (ExportImage(img, outPath.string().c_str()))
                {
                    const size_t n = g_dumpedCount.fetch_add(1u, std::memory_order_relaxed) + 1u;
                    if (n == 1u)
                    {
                        std::cout << "[PMW2][HDTex] First texture dumped: " << outPath.string() << std::endl;
                    }
                }
            }
        }
    }

    uint64_t computeTextureHash(const uint8_t *rgba, uint32_t width, uint32_t height)
    {
        // 64-bit FNV-1a over dimensions + RGBA8 bytes (fast, deterministic, low collision)
        uint64_t h = 14695981039346656037ull;
        auto mix64 = [&](uint64_t v)
        {
            h ^= v;
            h *= 1099511628211ull;
        };
        mix64((static_cast<uint64_t>(width) << 32) | static_cast<uint64_t>(height));

        const size_t totalBytes = static_cast<size_t>(width) * static_cast<size_t>(height) * 4u;
        const size_t words = totalBytes / 8u;
        const uint64_t *p64 = reinterpret_cast<const uint64_t *>(rgba);
        for (size_t i = 0; i < words; ++i)
        {
            uint64_t w = 0u;
            std::memcpy(&w, p64 + i, sizeof(uint64_t));
            mix64(w);
        }
        for (size_t i = words * 8u; i < totalBytes; ++i)
        {
            h ^= static_cast<uint64_t>(rgba[i]);
            h *= 1099511628211ull;
        }
        return h;
    }

    void initialize()
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        const std::filesystem::path baseDir = std::filesystem::current_path() / "mods" / "textures";
        g_hdDir = baseDir / "hd";
        g_dumpDir = baseDir / "dump";
        g_index.clear();
        g_ramCache.clear();

        std::error_code ec;
        if (std::filesystem::exists(g_hdDir, ec) && std::filesystem::is_directory(g_hdDir, ec))
        {
            for (const auto &entry : std::filesystem::recursive_directory_iterator(g_hdDir, ec))
            {
                if (!entry.is_regular_file())
                    continue;
                std::string ext = entry.path().extension().string();
                for (char &c : ext)
                    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                if (ext != ".png" && ext != ".tga" && ext != ".bmp" && ext != ".dds")
                    continue;
                uint64_t hash = 0u;
                if (parseHashFromFilename(entry.path().stem().string(), hash))
                {
                    g_index[hash] = entry.path();
                }
            }
        }

        if (!g_initialized)
        {
            g_initialized = true;
            g_dumpStop = false;
            g_dumpThread = std::thread(dumpWorkerLoop);
        }

        std::cout << "[PMW2][HDTex] Indexed " << g_index.size()
                  << " HD replacement textures from " << g_hdDir.string() << std::endl;
    }

    void shutdown()
    {
        {
            std::lock_guard<std::mutex> lock(g_dumpMutex);
            g_dumpStop = true;
        }
        g_dumpCv.notify_all();
        if (g_dumpThread.joinable())
            g_dumpThread.join();

        std::lock_guard<std::mutex> lock(g_mutex);
        g_ramCache.clear();
        g_index.clear();
        g_dumpedHashes.clear();
        g_initialized = false;
    }

    bool tryLoadReplacement(uint64_t hash, HdImageData &outImg)
    {
        std::filesystem::path filePath;
        {
            std::lock_guard<std::mutex> lock(g_mutex);
            auto idxIt = g_index.find(hash);
            if (idxIt == g_index.end())
                return false;
            auto ramIt = g_ramCache.find(hash);
            if (ramIt != g_ramCache.end())
            {
                outImg = ramIt->second;
                return true;
            }
            filePath = idxIt->second;
        }

        Image img = LoadImage(filePath.string().c_str());
        if (!img.data || img.width <= 0 || img.height <= 0)
        {
            if (img.data)
                UnloadImage(img);
            return false;
        }
        if (img.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8)
        {
            ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        }

        HdImageData loaded{};
        loaded.width = static_cast<uint32_t>(img.width);
        loaded.height = static_cast<uint32_t>(img.height);
        const size_t bytes = static_cast<size_t>(loaded.width) * static_cast<size_t>(loaded.height) * 4u;
        loaded.rgba.resize(bytes);
        std::memcpy(loaded.rgba.data(), img.data, bytes);
        UnloadImage(img);

        const size_t n = g_loadedCount.fetch_add(1u, std::memory_order_relaxed) + 1u;
        if (n == 1u)
        {
            std::cout << "[PMW2][HDTex] First HD texture active: " << filePath.filename().string()
                      << " (" << loaded.width << "x" << loaded.height << ")" << std::endl;
        }

        {
            std::lock_guard<std::mutex> lock(g_mutex);
            if (g_ramCache.size() < 256u)
                g_ramCache.emplace(hash, loaded);
        }
        outImg = std::move(loaded);
        return true;
    }

    void enqueueDump(uint64_t hash, uint32_t width, uint32_t height, const uint8_t *rgba)
    {
        if (!rgba || width < 8u || height < 8u)
            return;
        {
            std::lock_guard<std::mutex> lock(g_mutex);
            if (!g_dumpedHashes.insert(hash).second)
                return;
        }

        DumpJob job{};
        job.hash = hash;
        job.width = width;
        job.height = height;
        const size_t bytes = static_cast<size_t>(width) * static_cast<size_t>(height) * 4u;
        job.rgba.assign(rgba, rgba + bytes);

        {
            std::lock_guard<std::mutex> lock(g_dumpMutex);
            if (g_dumpQueue.size() < 256u)
                g_dumpQueue.push_back(std::move(job));
        }
        g_dumpCv.notify_one();
    }

    size_t indexedReplacementCount()
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        return g_index.size();
    }

    size_t loadedReplacementCount()
    {
        return g_loadedCount.load(std::memory_order_relaxed);
    }

    size_t dumpedTextureCount()
    {
        return g_dumpedCount.load(std::memory_order_relaxed);
    }
}
