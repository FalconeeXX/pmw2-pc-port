#pragma once

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

namespace pmw2_gfx
{
    struct GraphicsConfig
    {
        // HD Texture Pack pipeline (OFF by default on public/RecompLauncher builds; private build opt-in)
        std::atomic<bool> enableHdTextures{false};
        std::atomic<bool> dumpHdTextures{false};

        // OpenGL 3.3 filtering & post-processing (clean vanilla PS2 presentation by default)
        std::atomic<bool> bilinearFilter{true};
        std::atomic<int> anisotropicFiltering{1}; // 1, 2, 4, 8, 16
        std::atomic<bool> enableMipmaps{false};
        std::atomic<bool> enableFxaa{false};
        std::atomic<bool> enableBloom{false};
        std::atomic<float> bloomIntensity{0.0f}; // 0.0 .. 1.0
        std::atomic<float> vibrance{0.0f};       // 0.0 .. 0.6

        // True 16:9 Hor+ Widescreen & FOV
        std::atomic<bool> trueWidescreen{true};
        std::atomic<float> fovScale{1.0f}; // 0.75 .. 1.35

        // Audio
        std::atomic<float> audioVolume{1.0f}; // 0.0 .. 1.0

        // Modern Controls & Feedback (Milestone 2 — disabled until verified in private build)
        std::atomic<bool> rightStickCamera{false};
        std::atomic<float> cameraSensitivity{1.0f}; // 0.25 .. 2.50
        std::atomic<bool> cameraInvertX{false};
        std::atomic<bool> cameraInvertY{false};
        std::atomic<bool> enableRumble{true};
        std::atomic<float> rumbleStrength{1.0f}; // 0.0 .. 1.0

        // Live overlay state (when true, game pad input is suppressed so overlay navigation doesn't move Pac-Man)
        std::atomic<bool> overlayOpen{false};

        // Bumped when HD textures or filtering settings change live so GSGlBackend refreshes
        std::atomic<uint64_t> textureSettingsGeneration{1u};

        // Resolved path of pmw2_config.ini for clean in-place saving
        std::string configIniPath;

        void notifyTextureSettingsChanged()
        {
            textureSettingsGeneration.fetch_add(1u, std::memory_order_release);
        }
    };

    inline GraphicsConfig &config()
    {
        static GraphicsConfig s_cfg{};
        static bool s_loaded = false;
        if (!s_loaded)
        {
            s_loaded = true;
            const std::vector<std::filesystem::path> candidates = {
                std::filesystem::current_path() / "pmw2_config.ini",
                std::filesystem::path("E:/Games/PS2/PC-Ports/pmw2-pc/pmw2_config.ini")
            };
            for (const auto &p : candidates)
            {
                std::ifstream in(p);
                if (!in.is_open())
                    continue;
                s_cfg.configIniPath = p.string();
                std::string line;
                while (std::getline(in, line))
                {
                    if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '[')
                        continue;
                    const auto eq = line.find('=');
                    if (eq == std::string::npos)
                        continue;
                    std::string k = line.substr(0, eq);
                    std::string v = line.substr(eq + 1);
                    auto trim = [](std::string &s)
                    {
                        while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r'))
                            s.pop_back();
                        size_t i = 0;
                        while (i < s.size() && (s[i] == ' ' || s[i] == '\t'))
                            ++i;
                        s = s.substr(i);
                    };
                    trim(k);
                    trim(v);
                    const bool vBool = (v == "1" || v == "true" || v == "True" || v == "TRUE");
                    if (k == "enable_hd_textures")
                        s_cfg.enableHdTextures.store(vBool, std::memory_order_relaxed);
                    else if (k == "dump_hd_textures")
                        s_cfg.dumpHdTextures.store(vBool, std::memory_order_relaxed);
                    else if (k == "bilinear_filter")
                        s_cfg.bilinearFilter.store(vBool, std::memory_order_relaxed);
                    else if (k == "anisotropic_filtering")
                        s_cfg.anisotropicFiltering.store(std::clamp(std::atoi(v.c_str()), 1, 16), std::memory_order_relaxed);
                    else if (k == "enable_mipmaps")
                        s_cfg.enableMipmaps.store(vBool, std::memory_order_relaxed);
                    else if (k == "fxaa")
                        s_cfg.enableFxaa.store(vBool, std::memory_order_relaxed);
                    else if (k == "bloom")
                        s_cfg.enableBloom.store(vBool, std::memory_order_relaxed);
                    else if (k == "bloom_intensity")
                        s_cfg.bloomIntensity.store(std::clamp(static_cast<float>(std::atof(v.c_str())), 0.0f, 1.0f), std::memory_order_relaxed);
                    else if (k == "vibrance")
                        s_cfg.vibrance.store(std::clamp(static_cast<float>(std::atof(v.c_str())), 0.0f, 0.6f), std::memory_order_relaxed);
                    else if (k == "true_widescreen")
                        s_cfg.trueWidescreen.store(vBool, std::memory_order_relaxed);
                    else if (k == "fov_scale")
                        s_cfg.fovScale.store(std::clamp(static_cast<float>(std::atof(v.c_str())), 0.75f, 1.35f), std::memory_order_relaxed);
                    else if (k == "audio_volume")
                        s_cfg.audioVolume.store(std::clamp(static_cast<float>(std::atof(v.c_str())), 0.0f, 1.0f), std::memory_order_relaxed);
                    else if (k == "right_stick_camera")
                        s_cfg.rightStickCamera.store(vBool, std::memory_order_relaxed);
                    else if (k == "camera_sensitivity")
                        s_cfg.cameraSensitivity.store(std::clamp(static_cast<float>(std::atof(v.c_str())), 0.25f, 2.50f), std::memory_order_relaxed);
                    else if (k == "camera_invert_x")
                        s_cfg.cameraInvertX.store(vBool, std::memory_order_relaxed);
                    else if (k == "camera_invert_y")
                        s_cfg.cameraInvertY.store(vBool, std::memory_order_relaxed);
                    else if (k == "enable_rumble")
                        s_cfg.enableRumble.store(vBool, std::memory_order_relaxed);
                    else if (k == "rumble_strength")
                        s_cfg.rumbleStrength.store(std::clamp(static_cast<float>(std::atof(v.c_str())), 0.0f, 1.0f), std::memory_order_relaxed);
                }

                // Optional env overrides for automated QA/tests
                if (const char *e = std::getenv("PMW2_DUMP_TEXTURES"))
                    s_cfg.dumpHdTextures.store(e[0] != '0', std::memory_order_relaxed);
                if (const char *e = std::getenv("PMW2_HD_TEXTURES"))
                    s_cfg.enableHdTextures.store(e[0] != '0', std::memory_order_relaxed);
                if (const char *e = std::getenv("PMW2_TRUE_WIDESCREEN"))
                    s_cfg.trueWidescreen.store(e[0] != '0', std::memory_order_relaxed);
                if (const char *e = std::getenv("PMW2_FOV_SCALE"))
                    s_cfg.fovScale.store(std::clamp(static_cast<float>(std::atof(e)), 0.75f, 1.35f), std::memory_order_relaxed);
                if (const char *e = std::getenv("PMW2_FXAA"))
                    s_cfg.enableFxaa.store(e[0] != '0', std::memory_order_relaxed);
                if (const char *e = std::getenv("PMW2_BLOOM"))
                    s_cfg.enableBloom.store(e[0] != '0', std::memory_order_relaxed);
                if (const char *e = std::getenv("PMW2_RIGHT_STICK_CAM"))
                    s_cfg.rightStickCamera.store(e[0] != '0', std::memory_order_relaxed);
                if (const char *e = std::getenv("PMW2_RUMBLE"))
                    s_cfg.enableRumble.store(e[0] != '0', std::memory_order_relaxed);

                std::cout << "[PMW2][GFX] HDTex=" << (s_cfg.enableHdTextures.load() ? "ON" : "OFF")
                          << " Dump=" << (s_cfg.dumpHdTextures.load() ? "ON" : "OFF")
                          << " Bilinear=" << (s_cfg.bilinearFilter.load() ? "ON" : "OFF")
                          << " AF=" << s_cfg.anisotropicFiltering.load() << "x"
                          << " FXAA=" << (s_cfg.enableFxaa.load() ? "ON" : "OFF")
                          << " Bloom=" << (s_cfg.enableBloom.load() ? "ON" : "OFF")
                          << "(" << s_cfg.bloomIntensity.load() << ")"
                          << " Vibrance=" << s_cfg.vibrance.load()
                          << " True16:9=" << (s_cfg.trueWidescreen.load() ? "ON" : "OFF")
                          << " FOV=" << s_cfg.fovScale.load()
                          << " Vol=" << s_cfg.audioVolume.load()
                          << " RStickCam=" << (s_cfg.rightStickCamera.load() ? "ON" : "OFF")
                          << " Rumble=" << (s_cfg.enableRumble.load() ? "ON" : "OFF") << std::endl;
                break;
            }
        }
        return s_cfg;
    }

    inline bool saveConfigToIni()
    {
        auto &c = config();
        std::filesystem::path iniPath = c.configIniPath.empty()
            ? (std::filesystem::current_path() / "pmw2_config.ini")
            : std::filesystem::path(c.configIniPath);

        auto fmtFloat = [](float v) -> std::string
        {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%.2f", v);
            return std::string(buf);
        };

        std::vector<std::pair<std::string, std::string>> updates = {
            {"bilinear_filter", c.bilinearFilter.load() ? "1" : "0"},
            {"stretch_widescreen", c.trueWidescreen.load() ? "1" : "0"},
            {"true_widescreen", c.trueWidescreen.load() ? "1" : "0"},
            {"fov_scale", fmtFloat(c.fovScale.load())},
            {"enable_hd_textures", c.enableHdTextures.load() ? "1" : "0"},
            {"dump_hd_textures", c.dumpHdTextures.load() ? "1" : "0"},
            {"anisotropic_filtering", std::to_string(c.anisotropicFiltering.load())},
            {"enable_mipmaps", c.enableMipmaps.load() ? "1" : "0"},
            {"fxaa", c.enableFxaa.load() ? "1" : "0"},
            {"bloom", c.enableBloom.load() ? "1" : "0"},
            {"bloom_intensity", fmtFloat(c.bloomIntensity.load())},
            {"vibrance", fmtFloat(c.vibrance.load())},
            {"audio_volume", fmtFloat(c.audioVolume.load())},
            {"right_stick_camera", c.rightStickCamera.load() ? "1" : "0"},
            {"camera_sensitivity", fmtFloat(c.cameraSensitivity.load())},
            {"camera_invert_x", c.cameraInvertX.load() ? "1" : "0"},
            {"camera_invert_y", c.cameraInvertY.load() ? "1" : "0"},
            {"enable_rumble", c.enableRumble.load() ? "1" : "0"},
            {"rumble_strength", fmtFloat(c.rumbleStrength.load())},
        };
        std::unordered_map<std::string, std::string> updateMap(updates.begin(), updates.end());
        std::unordered_map<std::string, bool> written;

        std::vector<std::string> lines;
        {
            std::ifstream in(iniPath);
            std::string line;
            while (std::getline(in, line))
            {
                if (!line.empty() && line.back() == '\r')
                    line.pop_back();
                if (!line.empty() && line[0] != '#' && line[0] != ';' && line[0] != '[')
                {
                    const auto eq = line.find('=');
                    if (eq != std::string::npos)
                    {
                        std::string k = line.substr(0, eq);
                        while (!k.empty() && (k.back() == ' ' || k.back() == '\t'))
                            k.pop_back();
                        size_t i = 0;
                        while (i < k.size() && (k[i] == ' ' || k[i] == '\t'))
                            ++i;
                        k = k.substr(i);
                        auto it = updateMap.find(k);
                        if (it != updateMap.end())
                        {
                            lines.push_back(k + "=" + it->second);
                            written[k] = true;
                            continue;
                        }
                    }
                }
                lines.push_back(line);
            }
        }

        for (const auto &kv : updates)
        {
            if (!written[kv.first])
            {
                lines.push_back(kv.first + "=" + kv.second);
            }
        }

        std::ofstream out(iniPath, std::ios::trunc);
        if (!out.is_open())
            return false;
        for (const auto &l : lines)
            out << l << "\n";
        out.flush();
        std::cout << "[PMW2][INI] Saved settings to " << iniPath.string() << std::endl;
        return out.good();
    }
}
