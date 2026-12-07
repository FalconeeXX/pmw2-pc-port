#pragma once

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "pmw2_perf_tap.h"

namespace pmw2_modding
{
    struct ModConfig
    {
        bool enableMods = true;
        bool skipIntroMovies = false;
        bool dumpAssetList = false;
        int startLevelId = -1; // -1 = normal boot, 1..54 = jump to level ID
        std::string customLevelArchive; // non-empty = override slot 50 archive name
        bool startLevelTriggered = false;
        bool initialized = false;

        // Opt-in automated multi-level performance & completion sweep (PMW2_SWEEP_LEVELS)
        bool sweepActive = false;
        bool sweepFinalCredits = false;
        std::vector<int> sweepQueue;
        size_t sweepIndex = 0;
        int sweepCpFrames = 110;
        int sweepBossFrames = 260;
        bool sweepLevelStarted = false;
        int sweepLevelFrames = 0;
        int sweepActiveLevelId = -1;
        std::vector<int> sweepCpTargets;
        size_t sweepCpPos = 0;
        int sweepNextCpFrame = 0;
        int sweepEndFrame = 0;
        int sweepCreditsFrames = 0;
        std::chrono::steady_clock::time_point sweepLoadStart = std::chrono::steady_clock::now();
    };

    inline ModConfig &config()
    {
        static ModConfig cfg;
        if (!cfg.initialized)
        {
            cfg.initialized = true;
            // 1. Parse [modding] keys from pmw2_config.ini
            const std::filesystem::path candidates[] = {
                std::filesystem::current_path() / "pmw2_config.ini",
                std::filesystem::path("E:/Games/PS2/pmw2-pc/pmw2_config.ini")
            };
            auto trim = [](std::string &s)
            {
                while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r' || s.back() == '\n'))
                    s.pop_back();
                size_t i = 0;
                while (i < s.size() && (s[i] == ' ' || s[i] == '\t'))
                    ++i;
                s = s.substr(i);
            };
            for (const auto &p : candidates)
            {
                std::ifstream in(p);
                if (!in.is_open())
                    continue;
                std::string line;
                while (std::getline(in, line))
                {
                    if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '[')
                        continue;
                    auto eq = line.find('=');
                    if (eq == std::string::npos)
                        continue;
                    std::string k = line.substr(0, eq);
                    std::string v = line.substr(eq + 1);
                    trim(k);
                    trim(v);
                    if (k == "enable_mods")
                        cfg.enableMods = (v == "1" || v == "true");
                    else if (k == "skip_intro_movies")
                        cfg.skipIntroMovies = (v == "1" || v == "true");
                    else if (k == "dump_archive_filelist")
                        cfg.dumpAssetList = (v == "1" || v == "true");
                    else if (k == "start_level" && !v.empty() && v != "-1")
                    {
                        char *endp = nullptr;
                        long id = std::strtol(v.c_str(), &endp, 10);
                        if (endp && *endp == '\0' && id >= 1 && id <= 54)
                        {
                            cfg.startLevelId = static_cast<int>(id);
                        }
                        else
                        {
                            cfg.startLevelId = 50; // Custom level slot
                            cfg.customLevelArchive = v;
                        }
                    }
                }
                break;
            }

            // 2. Environment variable overrides (for automated testing & quick launches)
            if (const char *envSkip = std::getenv("PMW2_SKIP_MOVIES"))
            {
                cfg.skipIntroMovies = (std::atoi(envSkip) != 0);
            }
            if (const char *envDump = std::getenv("PMW2_DUMP_ASSETS"))
            {
                cfg.dumpAssetList = (std::atoi(envDump) != 0);
            }
            if (const char *envLevel = std::getenv("PMW2_START_LEVEL"))
            {
                if (envLevel[0] != '\0')
                {
                    char *endp = nullptr;
                    long id = std::strtol(envLevel, &endp, 10);
                    if (endp && *endp == '\0' && id >= 1 && id <= 54)
                    {
                        cfg.startLevelId = static_cast<int>(id);
                        cfg.customLevelArchive.clear();
                    }
                    else
                    {
                        cfg.startLevelId = 50;
                        cfg.customLevelArchive = envLevel;
                    }
                }
            }

            if (const char *envSweep = std::getenv("PMW2_SWEEP_LEVELS"))
            {
                if (envSweep[0] != '\0')
                {
                    std::stringstream ss(envSweep);
                    std::string tok;
                    while (std::getline(ss, tok, ','))
                    {
                        trim(tok);
                        if (tok.empty()) continue;
                        int id = std::atoi(tok.c_str());
                        if (id >= 1 && id <= 54)
                            cfg.sweepQueue.push_back(id);
                    }
                    if (!cfg.sweepQueue.empty())
                    {
                        cfg.sweepActive = true;
                        cfg.skipIntroMovies = true;
                        cfg.startLevelId = cfg.sweepQueue[0];
                        cfg.customLevelArchive.clear();
                        cfg.sweepLoadStart = std::chrono::steady_clock::now();
                        if (const char *cpf = std::getenv("PMW2_SWEEP_CP_FRAMES"))
                            cfg.sweepCpFrames = std::max(30, std::atoi(cpf));
                        if (const char *bf = std::getenv("PMW2_SWEEP_BOSS_FRAMES"))
                            cfg.sweepBossFrames = std::max(60, std::atoi(bf));
                        if (const char *fc = std::getenv("PMW2_SWEEP_FINAL_CREDITS"))
                            cfg.sweepFinalCredits = (std::atoi(fc) != 0);
                        else
                            cfg.sweepFinalCredits = (cfg.sweepQueue.back() == 49);
                    }
                }
            }

            if (cfg.skipIntroMovies || cfg.startLevelId >= 1 || cfg.dumpAssetList || cfg.sweepActive)
            {
                std::cout << "[PMW2][MOD] Config: enable_mods=" << (cfg.enableMods ? 1 : 0)
                          << " skip_movies=" << (cfg.skipIntroMovies ? 1 : 0)
                          << " start_level=" << cfg.startLevelId;
                if (!cfg.customLevelArchive.empty())
                    std::cout << " (custom='" << cfg.customLevelArchive << "')";
                std::cout << " dump_assets=" << (cfg.dumpAssetList ? 1 : 0) << std::endl;
            }
        }
        return cfg;
    }

    inline std::string normalizeRelPath(const std::string &raw)
    {
        std::string s = raw;
        for (char &c : s)
        {
            if (c == '\\')
                c = '/';
        }
        while (!s.empty() && (s.front() == '/' || s.front() == '.'))
        {
            if (s.size() >= 2 && s[0] == '.' && s[1] == '/')
                s.erase(0, 2);
            else if (s[0] == '/')
                s.erase(0, 1);
            else
                break;
        }
        return s;
    }

    inline void logAssetRequest(const std::string &assetPath)
    {
        if (!config().dumpAssetList || assetPath.empty())
            return;
        static std::mutex mtx;
        static std::unordered_set<std::string> seen;
        std::lock_guard<std::mutex> lock(mtx);
        if (!seen.insert(assetPath).second)
            return;
        std::error_code ec;
        std::filesystem::create_directories(std::filesystem::current_path() / "logs", ec);
        std::ofstream out(std::filesystem::current_path() / "logs" / "pmw2_assets.txt", std::ios::app);
        if (out.is_open())
        {
            out << assetPath << "\n";
        }
    }

    inline bool findLooseModFile(const std::string &assetPath, std::filesystem::path &outPath)
    {
        if (!config().enableMods || assetPath.empty())
            return false;

        const std::string norm = normalizeRelPath(assetPath);
        if (norm.empty())
            return false;

        const std::filesystem::path baseDir = std::filesystem::current_path() / "mods" / "unpacked";
        std::error_code ec;
        if (!std::filesystem::exists(baseDir, ec))
            return false;

        // 1. Exact relative path inside mods/unpacked/
        std::filesystem::path p1 = baseDir / norm;
        if (std::filesystem::is_regular_file(p1, ec))
        {
            outPath = p1;
            return true;
        }

        // 2. Basename fallback inside mods/unpacked/
        std::filesystem::path leaf = std::filesystem::path(norm).filename();
        if (!leaf.empty())
        {
            std::filesystem::path p2 = baseDir / leaf;
            if (std::filesystem::is_regular_file(p2, ec))
            {
                outPath = p2;
                return true;
            }
        }
        return false;
    }

    inline bool readHostFileBytes(const std::filesystem::path &path, std::vector<uint8_t> &outBytes)
    {
        std::ifstream f(path, std::ios::binary | std::ios::ate);
        if (!f.is_open())
            return false;
        const std::streamsize sz = f.tellg();
        if (sz < 0)
            return false;
        f.seekg(0, std::ios::beg);
        outBytes.resize(static_cast<size_t>(sz));
        if (sz > 0 && !f.read(reinterpret_cast<char *>(outBytes.data()), sz))
            return false;
        return true;
    }

    // Track already-patched archive entries for the current pool base so we don't re-allocate on repeated lookups
    inline bool tryOverrideCachedEntry(
        uint8_t *rdram,
        uint32_t gp,
        uint32_t entryAddr,
        const std::string &assetPath)
    {
        std::filesystem::path modFile;
        if (!findLooseModFile(assetPath, modFile))
            return false;

        constexpr uint32_t kRamMask = 0x01FFFFFFu;
        auto rd32 = [&](uint32_t va) -> uint32_t {
            uint32_t v = 0;
            std::memcpy(&v, rdram + (va & kRamMask), 4);
            return v;
        };
        auto wr32 = [&](uint32_t va, uint32_t v) {
            std::memcpy(rdram + (va & kRamMask), &v, 4);
        };

        const uint32_t poolBase = rd32(gp - 0x4138u);
        const uint32_t poolOffset = rd32(gp - 0x4134u);
        const uint32_t poolCap = rd32(gp - 0x4130u);
        if (poolBase == 0 || poolCap == 0)
            return false;

        static std::unordered_map<uint32_t, std::pair<uint32_t, uint32_t>> patched;
        auto it = patched.find(entryAddr);
        const uint32_t curPtr = rd32(entryAddr + 0x0Cu);
        if (it != patched.end() && it->second.first == poolBase && it->second.second == curPtr)
        {
            return true; // Already overridden in this archive pool
        }

        std::vector<uint8_t> bytes;
        if (!readHostFileBytes(modFile, bytes))
            return false;

        const uint32_t sz = static_cast<uint32_t>(bytes.size());
        const uint32_t nextOff = (poolOffset + sz + 127u) & ~127u;
        if (nextOff > poolCap)
        {
            std::cerr << "[PMW2][MOD] Archive pool full, cannot override '" << assetPath
                      << "' (" << sz << " bytes)" << std::endl;
            return false;
        }

        const uint32_t destVa = poolBase + poolOffset;
        if (sz > 0)
        {
            std::memcpy(rdram + (destVa & kRamMask), bytes.data(), sz);
        }
        wr32(gp - 0x4134u, nextOff);
        wr32(entryAddr + 0x04u, sz);
        wr32(entryAddr + 0x08u, sz);
        wr32(entryAddr + 0x0Cu, destVa);
        wr32(entryAddr + 0x18u, destVa);

        patched[entryAddr] = {poolBase, destVa};
        std::cout << "[PMW2][MOD] Overrode archive asset '" << assetPath
                  << "' <- " << modFile.string() << " (" << sz << " bytes)" << std::endl;
        return true;
    }

    inline uint32_t tryLoadNewLooseAsset(
        uint8_t *rdram,
        uint32_t destVa,
        uint32_t sizeOutVa,
        uint32_t poolOffset,
        uint32_t poolCap,
        const std::string &assetPath)
    {
        std::filesystem::path modFile;
        if (!findLooseModFile(assetPath, modFile))
            return 0u;

        std::vector<uint8_t> bytes;
        if (!readHostFileBytes(modFile, bytes))
            return 0u;

        const uint32_t sz = static_cast<uint32_t>(bytes.size());
        if (poolOffset + sz + 128u > poolCap)
        {
            std::cerr << "[PMW2][MOD] Archive pool full for new custom asset '" << assetPath << "'" << std::endl;
            return 0u;
        }

        constexpr uint32_t kRamMask = 0x01FFFFFFu;
        if (sz > 0)
        {
            std::memcpy(rdram + (destVa & kRamMask), bytes.data(), sz);
        }
        std::memcpy(rdram + (sizeOutVa & kRamMask), &sz, 4);
        std::cout << "[PMW2][MOD] Loaded NEW custom asset '" << assetPath
                  << "' <- " << modFile.string() << " (" << sz << " bytes)" << std::endl;
        return destVa;
    }
} // namespace pmw2_modding
