#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <uxtheme.h>

#include "iso9660.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace fs = std::filesystem;

namespace
{

constexpr int kWinW = 820;
constexpr int kWinH = 682;

// Pac-Man World 2 Arcade Dark Palette
constexpr COLORREF kColBg         = RGB(12, 18, 40);    // Deep arcade navy
constexpr COLORREF kColBanner     = RGB(16, 27, 68);    // Header navy
constexpr COLORREF kColCard       = RGB(20, 32, 72);    // Card surface
constexpr COLORREF kColCardBorder = RGB(46, 98, 214);   // Maze neon blue
constexpr COLORREF kColGold       = RGB(255, 214, 0);   // Pac-Man yellow
constexpr COLORREF kColGoldHover  = RGB(255, 232, 77);  // Bright Pac-Man yellow
constexpr COLORREF kColGoldPress  = RGB(230, 184, 0);   // Pressed gold
constexpr COLORREF kColText       = RGB(242, 246, 255); // Crisp white text
constexpr COLORREF kColSubText    = RGB(176, 204, 255); // Soft arcade blue-white
constexpr COLORREF kColEditBg     = RGB(13, 21, 48);    // Input dark bg
constexpr COLORREF kColBtnBg      = RGB(28, 46, 102);   // Secondary button
constexpr COLORREF kColBtnHover   = RGB(38, 64, 138);   // Secondary button hover
constexpr COLORREF kColBtnDis     = RGB(24, 32, 58);    // Disabled button
constexpr COLORREF kColOk         = RGB(92, 255, 157);  // Valid green
constexpr COLORREF kColWarn       = RGB(255, 214, 72);  // Warning yellow
constexpr COLORREF kColErr        = RGB(255, 108, 130); // Error red
constexpr COLORREF kColDarkText   = RGB(12, 18, 40);    // Dark text on gold button

constexpr int ID_EDIT_ISO         = 101;
constexpr int ID_BTN_BROWSE       = 102;
constexpr int ID_LBL_ISO_STATUS   = 103;
constexpr int ID_COMBO_RES        = 104;
constexpr int ID_COMBO_SCALE      = 105;
constexpr int ID_COMBO_FOV        = 106;
constexpr int ID_COMBO_AF         = 107;
constexpr int ID_CHK_FULLSCREEN   = 108;
constexpr int ID_CHK_WIDESCREEN   = 109;
constexpr int ID_CHK_FXAA         = 110;
constexpr int ID_CHK_BLOOM        = 111;
constexpr int ID_CHK_FPS          = 112;
constexpr int ID_CHK_SKIP_INTRO   = 113;
constexpr int ID_CHK_HD_TEX       = 114;
constexpr int ID_CHK_DUMP_TEX     = 115;
constexpr int ID_CHK_MODS         = 116;
constexpr int ID_LBL_HD_STATUS    = 117;
constexpr int ID_PROGRESS         = 118;
constexpr int ID_LBL_PROGRESS     = 119;
constexpr int ID_BTN_PLAY         = 120;
constexpr int ID_BTN_REEXTRACT    = 121;
constexpr int ID_BTN_MODS_DIR     = 122;
constexpr int ID_BTN_HD_DIR       = 123;

constexpr UINT WM_EXTRACT_PROGRESS = WM_APP + 1;
constexpr UINT WM_EXTRACT_DONE     = WM_APP + 2;

struct ResolutionOption
{
    const wchar_t *label;
    int width;
    int height;
};

static constexpr ResolutionOption kResolutions[] = {
    {L"1280 x 720  (HD)",        1280, 720},
    {L"1600 x 900  (HD+)",       1600, 900},
    {L"1920 x 1080 (Full HD)",   1920, 1080},
    {L"2560 x 1440 (2K QHD)",    2560, 1440},
    {L"3840 x 2160 (4K UHD)",    3840, 2160},
};

struct FovOption
{
    const wchar_t *label;
    const char *iniValue;
    float value;
};

static constexpr FovOption kFovOptions[] = {
    {L"Narrow (0.90x)",     "0.90", 0.90f},
    {L"Default (1.00x)",    "1.0",  1.00f},
    {L"Wide (1.10x)",       "1.10", 1.10f},
    {L"Ultra Wide (1.20x)", "1.20", 1.20f},
};

struct AfOption
{
    const wchar_t *label;
    int value;
};

static constexpr AfOption kAfOptions[] = {
    {L"16x (Recommended)", 16},
    {L"8x",                 8},
    {L"4x",                 4},
    {L"Off (1x)",           1},
};

struct LauncherConfig
{
    std::wstring isoPath;
    int width = 1920;
    int height = 1080;
    int gpuScale = 2;
    bool fullscreen = false;
    bool widescreen = true;
    bool showFps = true;
    bool skipIntro = false;
    bool enableMods = true;
    bool enableHdTextures = false;
    bool dumpHdTextures = false;
    int anisotropicFiltering = 1;
    bool fxaa = false;
    bool bloom = false;
    float fovScale = 1.0f;
};

struct AppState
{
    HWND hwnd = nullptr;
    HFONT fontUi = nullptr;
    HFONT fontBold = nullptr;
    HFONT fontSection = nullptr;
    HFONT fontTitle = nullptr;
    HFONT fontPlay = nullptr;
    HBRUSH brBg = nullptr;
    HBRUSH brCard = nullptr;
    HBRUSH brEdit = nullptr;
    fs::path baseDir;
    LauncherConfig cfg;
    bool isoValid = false;
    int isoStatusState = 0; // 0 = warn, 1 = ok, 2 = err
    std::atomic<bool> extracting{false};
    std::atomic<bool> cancelExtract{false};
    bool launchAfterExtract = false;
    std::thread worker;
    std::mutex statusMutex;
    std::wstring progressText;
    int progressPercent = 0;
    bool extractSuccess = false;
    std::wstring extractError;
};

AppState g_app;

void enableDarkTitleBar(HWND hwnd)
{
    HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
    if (!dwm) return;
    using DwmSetWindowAttributeFn = HRESULT(WINAPI *)(HWND, DWORD, LPCVOID, DWORD);
    auto fn = reinterpret_cast<DwmSetWindowAttributeFn>(GetProcAddress(dwm, "DwmSetWindowAttribute"));
    if (fn)
    {
        const BOOL dark = TRUE;
        fn(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));
        fn(hwnd, 19 /* legacy Win10 dark mode */, &dark, sizeof(dark));
    }
    FreeLibrary(dwm);
}

std::wstring utf8ToWide(const std::string &s)
{
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring out(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), out.data(), n);
    return out;
}

std::string wideToUtf8(const std::wstring &s)
{
    if (s.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), out.data(), n, nullptr, nullptr);
    return out;
}

fs::path getExecutableDir()
{
    wchar_t buf[MAX_PATH * 4]{};
    const DWORD len = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(std::size(buf)));
    if (len == 0)
        return fs::current_path();
    return fs::path(buf).parent_path();
}

fs::path findRunnerExe(const fs::path &baseDir)
{
    const fs::path candidates[] = {
        baseDir / "ps2EntryRunner.exe",
        baseDir / "bin" / "ps2EntryRunner.exe",
        baseDir / "PS2Recomp" / "build" / "ps2xRuntime" / "ps2EntryRunner.exe",
    };
    std::error_code ec;
    for (const auto &c : candidates)
    {
        if (fs::is_regular_file(c, ec) && !ec)
            return c;
    }
    return {};
}

bool isGameDataReady(const fs::path &baseDir)
{
    std::error_code ec;
    const fs::path gd = baseDir / "game_data";
    return fs::is_regular_file(gd / "SCES_508.88", ec) &&
           fs::is_directory(gd / "LEVELS", ec) &&
           fs::is_directory(gd / "MODULES", ec) &&
           fs::is_directory(gd / "MOVIES", ec);
}

size_t countHdTextureFiles(const fs::path &baseDir)
{
    std::error_code ec;
    const fs::path hdDir = baseDir / "mods" / "textures" / "hd";
    if (!fs::exists(hdDir, ec) || !fs::is_directory(hdDir, ec))
        return 0u;
    size_t count = 0u;
    for (const auto &e : fs::recursive_directory_iterator(hdDir, ec))
    {
        if (!e.is_regular_file(ec)) continue;
        std::wstring ext = e.path().extension().wstring();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
        if (ext == L".png" || ext == L".dds" || ext == L".tga" || ext == L".bmp")
            ++count;
    }
    return count;
}

std::string trimStr(std::string s)
{
    auto isSpace = [](unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
    while (!s.empty() && isSpace(static_cast<unsigned char>(s.front()))) s.erase(s.begin());
    while (!s.empty() && isSpace(static_cast<unsigned char>(s.back()))) s.pop_back();
    return s;
}

void loadConfigs(const fs::path &baseDir, LauncherConfig &cfg)
{
    // 1. Launcher settings (ISO path)
    {
        std::ifstream in(baseDir / "pmw2_launcher.ini");
        std::string line;
        while (std::getline(in, line))
        {
            const size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            const std::string k = trimStr(line.substr(0, eq));
            const std::string v = trimStr(line.substr(eq + 1));
            if (k == "iso_path" && !v.empty())
                cfg.isoPath = utf8ToWide(v);
        }
    }

    // Auto-detect PAL ISO in baseDir or parent dirs if not set yet
    if (cfg.isoPath.empty() || !fs::exists(cfg.isoPath))
    {
        fs::path dir = baseDir;
        for (int d = 0; d < 3 && !dir.empty(); ++d)
        {
            std::error_code ec;
            for (const auto &entry : fs::directory_iterator(dir, ec))
            {
                if (!entry.is_regular_file(ec)) continue;
                std::wstring ext = entry.path().extension().wstring();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
                if (ext == L".iso")
                {
                    const auto val = iso9660::validateIso(entry.path(), nullptr, true);
                    if (val.ok && val.isPmw2Pal)
                    {
                        cfg.isoPath = entry.path().wstring();
                        break;
                    }
                }
            }
            if (!cfg.isoPath.empty()) break;
            if (dir == dir.parent_path()) break;
            dir = dir.parent_path();
        }
    }

    // 2. Game settings (pmw2_config.ini)
    {
        std::ifstream in(baseDir / "pmw2_config.ini");
        std::string line;
        while (std::getline(in, line))
        {
            const std::string t = trimStr(line);
            if (t.empty() || t[0] == '#' || t[0] == '[') continue;
            const size_t eq = t.find('=');
            if (eq == std::string::npos) continue;
            const std::string k = trimStr(t.substr(0, eq));
            const std::string v = trimStr(t.substr(eq + 1));
            try
            {
                if (k == "width") cfg.width = std::stoi(v);
                else if (k == "height") cfg.height = std::stoi(v);
                else if (k == "gpu_scale") cfg.gpuScale = std::clamp(std::stoi(v), 1, 4);
                else if (k == "fullscreen") cfg.fullscreen = (std::stoi(v) != 0);
                else if (k == "widescreen_stretch" || k == "true_widescreen") cfg.widescreen = (std::stoi(v) != 0);
                else if (k == "show_fps") cfg.showFps = (std::stoi(v) != 0);
                else if (k == "skip_intro_movies") cfg.skipIntro = (std::stoi(v) != 0);
                else if (k == "enable_mods") cfg.enableMods = (std::stoi(v) != 0);
                else if (k == "enable_hd_textures") cfg.enableHdTextures = (std::stoi(v) != 0);
                else if (k == "dump_hd_textures") cfg.dumpHdTextures = (std::stoi(v) != 0);
                else if (k == "anisotropic_filtering") cfg.anisotropicFiltering = std::clamp(std::stoi(v), 1, 16);
                else if (k == "fxaa") cfg.fxaa = (std::stoi(v) != 0);
                else if (k == "bloom") cfg.bloom = (std::stoi(v) != 0);
                else if (k == "fov_scale") cfg.fovScale = std::clamp(std::stof(v), 0.75f, 1.35f);
            }
            catch (...) {}
        }
    }
}

void saveConfigs(const fs::path &baseDir, const LauncherConfig &cfg)
{
    {
        std::ofstream out(baseDir / "pmw2_launcher.ini", std::ios::trunc);
        out << "# Pac-Man World 2 PC Port Launcher Settings\n";
        out << "iso_path = " << wideToUtf8(cfg.isoPath) << "\n";
    }

    const fs::path cfgPath = baseDir / "pmw2_config.ini";
    std::vector<std::string> lines;
    bool hasFile = false;
    {
        std::ifstream in(cfgPath);
        if (in)
        {
            hasFile = true;
            std::string line;
            while (std::getline(in, line))
            {
                if (!line.empty() && line.back() == '\r') line.pop_back();
                lines.push_back(line);
            }
        }
    }

    auto setOrAppend = [&](const std::string &key, const std::string &val)
    {
        for (auto &l : lines)
        {
            const std::string t = trimStr(l);
            if (t.empty() || t[0] == '#' || t[0] == '[') continue;
            const size_t eq = t.find('=');
            if (eq != std::string::npos && trimStr(t.substr(0, eq)) == key)
            {
                l = key + " = " + val;
                return;
            }
        }
        lines.push_back(key + " = " + val);
    };

    char fovBuf[32];
    std::snprintf(fovBuf, sizeof(fovBuf), "%.2f", cfg.fovScale);

    if (!hasFile)
    {
        lines = {
            "# Pac-Man World 2 - Native PC Port Configuration",
            "",
            "[display]",
            "width = " + std::to_string(cfg.width),
            "height = " + std::to_string(cfg.height),
            "target_fps = 60",
            "fullscreen = " + std::to_string(cfg.fullscreen ? 1 : 0),
            "widescreen_stretch = " + std::to_string(cfg.widescreen ? 1 : 0),
            "show_fps = " + std::to_string(cfg.showFps ? 1 : 0),
            "bilinear_filter = 1",
            "gpu_backend = 1",
            "gpu_scale = " + std::to_string(cfg.gpuScale),
            "",
            "[graphics]",
            "true_widescreen = " + std::to_string(cfg.widescreen ? 1 : 0),
            std::string("fov_scale = ") + fovBuf,
            "anisotropic_filtering = " + std::to_string(cfg.anisotropicFiltering),
            "enable_mipmaps = 1",
            "fxaa = " + std::to_string(cfg.fxaa ? 1 : 0),
            "bloom = " + std::to_string(cfg.bloom ? 1 : 0),
            "bloom_intensity = 0.26",
            "vibrance = 0.12",
            "enable_hd_textures = " + std::to_string(cfg.enableHdTextures ? 1 : 0),
            "dump_hd_textures = " + std::to_string(cfg.dumpHdTextures ? 1 : 0),
            "",
            "[modding]",
            "enable_mods = " + std::to_string(cfg.enableMods ? 1 : 0),
            "skip_intro_movies = " + std::to_string(cfg.skipIntro ? 1 : 0),
            "start_level = -1",
            "dump_archive_filelist = 0",
        };
    }
    else
    {
        setOrAppend("width", std::to_string(cfg.width));
        setOrAppend("height", std::to_string(cfg.height));
        setOrAppend("fullscreen", std::to_string(cfg.fullscreen ? 1 : 0));
        setOrAppend("widescreen_stretch", std::to_string(cfg.widescreen ? 1 : 0));
        setOrAppend("true_widescreen", std::to_string(cfg.widescreen ? 1 : 0));
        setOrAppend("fov_scale", fovBuf);
        setOrAppend("anisotropic_filtering", std::to_string(cfg.anisotropicFiltering));
        setOrAppend("fxaa", std::to_string(cfg.fxaa ? 1 : 0));
        setOrAppend("bloom", std::to_string(cfg.bloom ? 1 : 0));
        setOrAppend("enable_hd_textures", std::to_string(cfg.enableHdTextures ? 1 : 0));
        setOrAppend("dump_hd_textures", std::to_string(cfg.dumpHdTextures ? 1 : 0));
        setOrAppend("show_fps", std::to_string(cfg.showFps ? 1 : 0));
        setOrAppend("gpu_backend", "1");
        setOrAppend("gpu_scale", std::to_string(cfg.gpuScale));
        setOrAppend("enable_mods", std::to_string(cfg.enableMods ? 1 : 0));
        setOrAppend("skip_intro_movies", std::to_string(cfg.skipIntro ? 1 : 0));
    }

    std::ofstream out(cfgPath, std::ios::trunc);
    for (size_t i = 0; i < lines.size(); ++i)
        out << lines[i] << "\n";
}

void readUiToConfig(HWND hwnd, LauncherConfig &cfg)
{
    wchar_t buf[MAX_PATH * 4]{};
    GetDlgItemTextW(hwnd, ID_EDIT_ISO, buf, static_cast<int>(std::size(buf)));
    cfg.isoPath = buf;

    const int resIdx = static_cast<int>(SendDlgItemMessageW(hwnd, ID_COMBO_RES, CB_GETCURSEL, 0, 0));
    if (resIdx >= 0 && resIdx < static_cast<int>(std::size(kResolutions)))
    {
        cfg.width = kResolutions[resIdx].width;
        cfg.height = kResolutions[resIdx].height;
    }
    const int scaleIdx = static_cast<int>(SendDlgItemMessageW(hwnd, ID_COMBO_SCALE, CB_GETCURSEL, 0, 0));
    if (scaleIdx >= 0 && scaleIdx < 4)
        cfg.gpuScale = scaleIdx + 1;

    const int fovIdx = static_cast<int>(SendDlgItemMessageW(hwnd, ID_COMBO_FOV, CB_GETCURSEL, 0, 0));
    if (fovIdx >= 0 && fovIdx < static_cast<int>(std::size(kFovOptions)))
        cfg.fovScale = kFovOptions[fovIdx].value;

    const int afIdx = static_cast<int>(SendDlgItemMessageW(hwnd, ID_COMBO_AF, CB_GETCURSEL, 0, 0));
    if (afIdx >= 0 && afIdx < static_cast<int>(std::size(kAfOptions)))
        cfg.anisotropicFiltering = kAfOptions[afIdx].value;

    cfg.fullscreen       = (IsDlgButtonChecked(hwnd, ID_CHK_FULLSCREEN) == BST_CHECKED);
    cfg.widescreen       = (IsDlgButtonChecked(hwnd, ID_CHK_WIDESCREEN) == BST_CHECKED);
    cfg.fxaa             = (IsDlgButtonChecked(hwnd, ID_CHK_FXAA) == BST_CHECKED);
    cfg.bloom            = (IsDlgButtonChecked(hwnd, ID_CHK_BLOOM) == BST_CHECKED);
    cfg.showFps          = (IsDlgButtonChecked(hwnd, ID_CHK_FPS) == BST_CHECKED);
    cfg.skipIntro        = (IsDlgButtonChecked(hwnd, ID_CHK_SKIP_INTRO) == BST_CHECKED);
    cfg.enableHdTextures = (IsDlgButtonChecked(hwnd, ID_CHK_HD_TEX) == BST_CHECKED);
    cfg.dumpHdTextures   = (IsDlgButtonChecked(hwnd, ID_CHK_DUMP_TEX) == BST_CHECKED);
    cfg.enableMods       = (IsDlgButtonChecked(hwnd, ID_CHK_MODS) == BST_CHECKED);
}

void refreshHdStatus(HWND hwnd)
{
    const size_t n = countHdTextureFiles(g_app.baseDir);
    std::wstringstream ss;
    if (n > 0)
        ss << L"HD Pack: " << n << L" texture(s) ready";
    else
        ss << L"HD Pack: empty (drop PNGs in mods\\textures\\hd)";
    SetDlgItemTextW(hwnd, ID_LBL_HD_STATUS, ss.str().c_str());
}

void refreshIsoStatus(HWND hwnd)
{
    readUiToConfig(hwnd, g_app.cfg);
    const bool ready = isGameDataReady(g_app.baseDir);
    if (g_app.cfg.isoPath.empty())
    {
        g_app.isoValid = false;
        g_app.isoStatusState = ready ? 1 : 0;
        SetDlgItemTextW(hwnd, ID_LBL_ISO_STATUS,
            ready ? L"game_data ready — full audio & gameplay enabled! (ISO optional)"
                  : L"Select your Pac-Man World 2 (Europe PAL, SCES_508.88) PS2 ISO.");
    }
    else
    {
        const auto val = iso9660::validateIso(fs::path(g_app.cfg.isoPath));
        g_app.isoValid = val.ok && val.isPmw2Pal;
        if (g_app.isoValid)
        {
            g_app.isoStatusState = 1;
            std::wstringstream ss;
            ss << L"Valid PAL ISO (SCES_508.88) — "
               << val.fileCount << L" files (" << (val.totalBytes / (1024 * 1024)) << L" MB). "
               << (ready ? L"Ready to play!" : L"Will extract on Play.");
            SetDlgItemTextW(hwnd, ID_LBL_ISO_STATUS, ss.str().c_str());
        }
        else
        {
            g_app.isoStatusState = 2;
            std::wstring msg = L"Invalid ISO: " + utf8ToWide(val.error);
            SetDlgItemTextW(hwnd, ID_LBL_ISO_STATUS, msg.c_str());
        }
    }

    const bool busy = g_app.extracting.load();
    EnableWindow(GetDlgItem(hwnd, ID_BTN_PLAY), !busy && (g_app.isoValid || ready));
    EnableWindow(GetDlgItem(hwnd, ID_BTN_REEXTRACT), !busy && g_app.isoValid);
    EnableWindow(GetDlgItem(hwnd, ID_BTN_BROWSE), !busy);
    InvalidateRect(GetDlgItem(hwnd, ID_LBL_ISO_STATUS), nullptr, TRUE);
    InvalidateRect(GetDlgItem(hwnd, ID_BTN_PLAY), nullptr, TRUE);
    InvalidateRect(GetDlgItem(hwnd, ID_BTN_REEXTRACT), nullptr, TRUE);
    InvalidateRect(GetDlgItem(hwnd, ID_BTN_BROWSE), nullptr, TRUE);
}

bool launchGameProcess(HWND hwnd)
{
    readUiToConfig(hwnd, g_app.cfg);
    saveConfigs(g_app.baseDir, g_app.cfg);

    const fs::path runner = findRunnerExe(g_app.baseDir);
    if (runner.empty())
    {
        MessageBoxW(hwnd,
            L"Could not find ps2EntryRunner.exe next to the launcher or in PS2Recomp\\build\\ps2xRuntime\\.",
            L"Pac-Man World 2 Launcher", MB_OK | MB_ICONERROR);
        return false;
    }

    const fs::path elfPath = g_app.baseDir / "game_data" / "SCES_508.88";
    if (!fs::is_regular_file(elfPath))
    {
        MessageBoxW(hwnd,
            L"game_data\\SCES_508.88 is missing. Please select your PS2 ISO and extract first.",
            L"Pac-Man World 2 Launcher", MB_OK | MB_ICONERROR);
        return false;
    }

    if (!g_app.cfg.isoPath.empty() && fs::is_regular_file(g_app.cfg.isoPath))
        SetEnvironmentVariableW(L"PS2X_CD_IMAGE", g_app.cfg.isoPath.c_str());

    const fs::path runnerDir = runner.parent_path();
    wchar_t oldPath[32768]{};
    GetEnvironmentVariableW(L"PATH", oldPath, static_cast<DWORD>(std::size(oldPath)));
    std::wstring newPath = runnerDir.wstring() + L";" + oldPath;
    SetEnvironmentVariableW(L"PATH", newPath.c_str());

    std::wstring cmdLine = L"\"" + runner.wstring() + L"\" \"" + elfPath.wstring() + L"\"";
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(runner.c_str(), cmdLine.data(), nullptr, nullptr, FALSE, 0, nullptr, g_app.baseDir.c_str(), &si, &pi))
    {
        const DWORD err = GetLastError();
        std::wstringstream ss;
        ss << L"Failed to launch ps2EntryRunner.exe (Windows error " << err << L").";
        MessageBoxW(hwnd, ss.str().c_str(), L"Pac-Man World 2 Launcher", MB_OK | MB_ICONERROR);
        return false;
    }

    CloseHandle(pi.hThread);
    // Keep launcher process alive (hidden) until the game exits so RecompLauncher
    // keeps the game session and RecompAchievements Named Pipe active.
    ShowWindow(hwnd, SW_HIDE);
    WaitForSingleObject(pi.hProcess, INFINITE);
    CloseHandle(pi.hProcess);
    return true;
}

void startExtraction(HWND hwnd, bool launchAfter)
{
    if (g_app.extracting.load())
        return;

    readUiToConfig(hwnd, g_app.cfg);
    saveConfigs(g_app.baseDir, g_app.cfg);

    if (!g_app.isoValid)
    {
        MessageBoxW(hwnd,
            L"Please select a valid Pac-Man World 2 (Europe PAL, SCES_508.88) ISO first.",
            L"Pac-Man World 2 Launcher", MB_OK | MB_ICONWARNING);
        return;
    }

    if (g_app.worker.joinable())
        g_app.worker.join();

    g_app.extracting = true;
    g_app.cancelExtract = false;
    g_app.launchAfterExtract = launchAfter;
    refreshIsoStatus(hwnd);
    SendDlgItemMessageW(hwnd, ID_PROGRESS, PBM_SETPOS, 0, 0);
    SetDlgItemTextW(hwnd, ID_LBL_PROGRESS, L"Extracting ISO to game_data\\ ...");

    const fs::path isoPath = g_app.cfg.isoPath;
    const fs::path destDir = g_app.baseDir / "game_data";

    g_app.worker = std::thread([hwnd, isoPath, destDir]()
    {
        std::string err;
        int lastPct = -1;
        const bool ok = iso9660::extractIso(
            isoPath, destDir,
            [&](uint64_t done, uint64_t total, const std::string &curFile)
            {
                const int pct = total > 0 ? static_cast<int>((done * 100u) / total) : 0;
                if (pct != lastPct || done == total)
                {
                    lastPct = pct;
                    std::lock_guard<std::mutex> lk(g_app.statusMutex);
                    g_app.progressPercent = pct;
                    g_app.progressText = L"Extracting (" + std::to_wstring(pct) + L"%): " + utf8ToWide(curFile);
                    PostMessageW(hwnd, WM_EXTRACT_PROGRESS, 0, 0);
                }
            },
            g_app.cancelExtract, err);

        {
            std::lock_guard<std::mutex> lk(g_app.statusMutex);
            g_app.extractSuccess = ok;
            g_app.extractError = utf8ToWide(err);
        }
        g_app.extracting = false;
        PostMessageW(hwnd, WM_EXTRACT_DONE, 0, 0);
    });
}

void browseIso(HWND hwnd)
{
    wchar_t fileBuf[MAX_PATH * 4]{};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = L"PS2 Disc Images (*.iso;*.bin)\0*.iso;*.bin\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = fileBuf;
    ofn.nMaxFile = static_cast<DWORD>(std::size(fileBuf));
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    ofn.lpstrTitle = L"Select Pac-Man World 2 (Europe PAL) PS2 ISO";

    if (GetOpenFileNameW(&ofn))
    {
        SetDlgItemTextW(hwnd, ID_EDIT_ISO, fileBuf);
        refreshIsoStatus(hwnd);
        saveConfigs(g_app.baseDir, g_app.cfg);
    }
}

void applyFont(HWND hCtrl, HFONT font)
{
    SendMessageW(hCtrl, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
}

void drawPacManBannerArt(HDC hdc)
{
    // Banner background
    RECT bannerRc{0, 0, kWinW, 102};
    HBRUSH brBanner = CreateSolidBrush(kColBanner);
    FillRect(hdc, &bannerRc, brBanner);
    DeleteObject(brBanner);

    // Top & bottom maze accent lines
    RECT topLine{0, 0, kWinW, 3};
    HBRUSH brBlue = CreateSolidBrush(kColCardBorder);
    FillRect(hdc, &topLine, brBlue);
    DeleteObject(brBlue);

    RECT goldLine{0, 99, kWinW, 102};
    HBRUSH brGold = CreateSolidBrush(kColGold);
    FillRect(hdc, &goldLine, brGold);

    // Pac-Man mascot (left)
    HPEN nullPen = static_cast<HPEN>(GetStockObject(NULL_PEN));
    HPEN oldPen = static_cast<HPEN>(SelectObject(hdc, nullPen));
    HBRUSH oldBrush = static_cast<HBRUSH>(SelectObject(hdc, brGold));
    Pie(hdc, 24, 16, 94, 86, 94, 28, 94, 74);

    // Pac-Man eye
    HBRUSH brEye = CreateSolidBrush(kColBanner);
    SelectObject(hdc, brEye);
    Ellipse(hdc, 56, 26, 65, 35);
    DeleteObject(brEye);

    // Pac-Dots + Power Pellet (right side)
    SelectObject(hdc, brGold);
    const int dotYs = 51;
    const int dotXs[] = {596, 624, 652, 680};
    for (int x : dotXs)
        Ellipse(hdc, x - 5, dotYs - 5, x + 5, dotYs + 5);
    // Power Pellet
    Ellipse(hdc, 712 - 9, dotYs - 9, 712 + 9, dotYs + 9);

    // Stylized Ghost (Inky cyan) at x=748..792, y=28..74
    HBRUSH brGhost = CreateSolidBrush(RGB(0, 224, 255));
    SelectObject(hdc, brGhost);
    Chord(hdc, 748, 28, 792, 72, 792, 50, 748, 50);
    Rectangle(hdc, 748, 49, 793, 72);
    // Ghost wavy skirt notches
    HBRUSH brCut = CreateSolidBrush(kColBanner);
    SelectObject(hdc, brCut);
    Ellipse(hdc, 753, 66, 765, 78);
    Ellipse(hdc, 765, 66, 777, 78);
    Ellipse(hdc, 777, 66, 789, 78);
    DeleteObject(brCut);
    // Ghost eyes
    HBRUSH brWhite = CreateSolidBrush(RGB(255, 255, 255));
    SelectObject(hdc, brWhite);
    Ellipse(hdc, 755, 40, 767, 53);
    Ellipse(hdc, 772, 40, 784, 53);
    DeleteObject(brWhite);
    HBRUSH brPupil = CreateSolidBrush(RGB(24, 64, 210));
    SelectObject(hdc, brPupil);
    Ellipse(hdc, 756, 44, 762, 50);
    Ellipse(hdc, 773, 44, 779, 50);
    DeleteObject(brPupil);
    DeleteObject(brGhost);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brGold);

    // Banner title text (drawn directly for razor-sharp transparency)
    SetBkMode(hdc, TRANSPARENT);
    HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, g_app.fontTitle));
    SetTextColor(hdc, kColGold);
    RECT titleRc{114, 16, 580, 54};
    DrawTextW(hdc, L"PAC-MAN WORLD 2", -1, &titleRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, g_app.fontUi);
    SetTextColor(hdc, kColSubText);
    RECT subRc{116, 54, 580, 82};
    DrawTextW(hdc, L"Native PC Port Launcher  \x2022  OpenGL 3.3 HD Remaster", -1, &subRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, oldFont);
}

void drawCard(HDC hdc, int x, int y, int w, int h, const wchar_t *title)
{
    HPEN pen = CreatePen(PS_SOLID, 2, kColCardBorder);
    HBRUSH br = CreateSolidBrush(kColCard);
    HPEN oldPen = static_cast<HPEN>(SelectObject(hdc, pen));
    HBRUSH oldBr = static_cast<HBRUSH>(SelectObject(hdc, br));
    RoundRect(hdc, x, y, x + w, y + h, 14, 14);
    SelectObject(hdc, oldBr);
    SelectObject(hdc, oldPen);
    DeleteObject(br);
    DeleteObject(pen);

    SetBkMode(hdc, TRANSPARENT);
    HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, g_app.fontSection));
    SetTextColor(hdc, kColGold);
    RECT titleRc{x + 16, y + 10, x + w - 16, y + 34};
    DrawTextW(hdc, title, -1, &titleRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, oldFont);
}

void drawOwnerButton(const DRAWITEMSTRUCT *dis)
{
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    const bool isPlay = (dis->CtlID == ID_BTN_PLAY);
    const bool disabled = (dis->itemState & ODS_DISABLED) != 0;
    const bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    const bool focused = (dis->itemState & ODS_FOCUS) != 0;

    // Fill outer corners with parent bg
    FillRect(hdc, &rc, g_app.brBg);

    COLORREF fillCol = kColBtnBg;
    COLORREF borderCol = kColCardBorder;
    COLORREF textCol = kColText;

    if (isPlay)
    {
        if (disabled)
        {
            fillCol = RGB(96, 86, 40);
            borderCol = RGB(120, 110, 60);
            textCol = RGB(180, 180, 170);
        }
        else if (pressed)
        {
            fillCol = kColGoldPress;
            borderCol = RGB(255, 240, 140);
            textCol = kColDarkText;
        }
        else
        {
            fillCol = focused ? kColGoldHover : kColGold;
            borderCol = RGB(255, 244, 160);
            textCol = kColDarkText;
        }
    }
    else
    {
        if (disabled)
        {
            fillCol = kColBtnDis;
            borderCol = RGB(40, 52, 86);
            textCol = RGB(120, 132, 160);
        }
        else if (pressed)
        {
            fillCol = kColBtnHover;
            borderCol = kColGold;
            textCol = kColGold;
        }
        else if (focused)
        {
            fillCol = kColBtnHover;
            borderCol = kColGold;
        }
    }

    HPEN pen = CreatePen(PS_SOLID, isPlay ? 2 : 1, borderCol);
    HBRUSH br = CreateSolidBrush(fillCol);
    HPEN oldPen = static_cast<HPEN>(SelectObject(hdc, pen));
    HBRUSH oldBr = static_cast<HBRUSH>(SelectObject(hdc, br));
    RoundRect(hdc, rc.left + 1, rc.top + 1, rc.right - 1, rc.bottom - 1, 10, 10);
    SelectObject(hdc, oldBr);
    SelectObject(hdc, oldPen);
    DeleteObject(br);
    DeleteObject(pen);

    wchar_t text[128]{};
    GetWindowTextW(dis->hwndItem, text, static_cast<int>(std::size(text)));
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, textCol);
    HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, isPlay ? g_app.fontPlay : g_app.fontBold));
    if (pressed)
        OffsetRect(&rc, 0, 1);
    DrawTextW(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, oldFont);
}

LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        g_app.hwnd = hwnd;
        enableDarkTitleBar(hwnd);

        g_app.brBg   = CreateSolidBrush(kColBg);
        g_app.brCard = CreateSolidBrush(kColCard);
        g_app.brEdit = CreateSolidBrush(kColEditBg);

        g_app.fontUi = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        g_app.fontBold = CreateFontW(-16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        g_app.fontSection = CreateFontW(-16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        g_app.fontTitle = CreateFontW(-30, 0, 0, 0, FW_EXTRABOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                      OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        g_app.fontPlay = CreateFontW(-18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");

        // Card 1: PS2 Disc Image (y=118..230)
        HWND hEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", g_app.cfg.isoPath.c_str(),
            WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_READONLY,
            40, 156, 592, 32, hwnd, reinterpret_cast<HMENU>(ID_EDIT_ISO), nullptr, nullptr);
        applyFont(hEdit, g_app.fontUi);

        HWND hBrowse = CreateWindowW(L"BUTTON", L"Browse ISO...",
            WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
            644, 155, 136, 34, hwnd, reinterpret_cast<HMENU>(ID_BTN_BROWSE), nullptr, nullptr);
        applyFont(hBrowse, g_app.fontBold);

        HWND hIsoStat = CreateWindowW(L"STATIC", L"",
            WS_CHILD | WS_VISIBLE | SS_ENDELLIPSIS,
            40, 196, 740, 24, hwnd, reinterpret_cast<HMENU>(ID_LBL_ISO_STATUS), nullptr, nullptr);
        applyFont(hIsoStat, g_app.fontBold);

        // Card 2: Display & Graphics (y=244..428)
        auto mkLabel = [&](const wchar_t *text, int x, int y, int w)
        {
            HWND h = CreateWindowW(L"STATIC", text, WS_CHILD | WS_VISIBLE,
                x, y, w, 24, hwnd, nullptr, nullptr, nullptr);
            applyFont(h, g_app.fontBold);
            return h;
        };

        mkLabel(L"Resolution:", 40, 286, 102);
        HWND hComboRes = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
            146, 282, 232, 200, hwnd, reinterpret_cast<HMENU>(ID_COMBO_RES), nullptr, nullptr);
        applyFont(hComboRes, g_app.fontUi);
        int selectedRes = 2;
        for (int i = 0; i < static_cast<int>(std::size(kResolutions)); ++i)
        {
            SendMessageW(hComboRes, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(kResolutions[i].label));
            if (kResolutions[i].width == g_app.cfg.width && kResolutions[i].height == g_app.cfg.height)
                selectedRes = i;
        }
        SendMessageW(hComboRes, CB_SETCURSEL, selectedRes, 0);

        mkLabel(L"3D Scale:", 408, 286, 94);
        HWND hComboScale = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
            506, 282, 274, 200, hwnd, reinterpret_cast<HMENU>(ID_COMBO_SCALE), nullptr, nullptr);
        applyFont(hComboScale, g_app.fontUi);
        const wchar_t *scales[] = {L"1x (PS2 Native)", L"2x (HD Recommended)", L"3x (2K Sharp)", L"4x (4K Ultra)"};
        for (auto *sc : scales)
            SendMessageW(hComboScale, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(sc));
        SendMessageW(hComboScale, CB_SETCURSEL, std::clamp(g_app.cfg.gpuScale - 1, 0, 3), 0);

        mkLabel(L"Camera FOV:", 40, 326, 102);
        HWND hComboFov = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
            146, 322, 232, 200, hwnd, reinterpret_cast<HMENU>(ID_COMBO_FOV), nullptr, nullptr);
        applyFont(hComboFov, g_app.fontUi);
        int selectedFov = 1;
        float bestDiff = 99.0f;
        for (int i = 0; i < static_cast<int>(std::size(kFovOptions)); ++i)
        {
            SendMessageW(hComboFov, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(kFovOptions[i].label));
            const float d = std::fabs(kFovOptions[i].value - g_app.cfg.fovScale);
            if (d < bestDiff) { bestDiff = d; selectedFov = i; }
        }
        SendMessageW(hComboFov, CB_SETCURSEL, selectedFov, 0);

        mkLabel(L"Anisotropic:", 408, 326, 94);
        HWND hComboAf = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
            506, 322, 274, 200, hwnd, reinterpret_cast<HMENU>(ID_COMBO_AF), nullptr, nullptr);
        applyFont(hComboAf, g_app.fontUi);
        int selectedAf = 0;
        for (int i = 0; i < static_cast<int>(std::size(kAfOptions)); ++i)
        {
            SendMessageW(hComboAf, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(kAfOptions[i].label));
            if (kAfOptions[i].value == g_app.cfg.anisotropicFiltering)
                selectedAf = i;
        }
        SendMessageW(hComboAf, CB_SETCURSEL, selectedAf, 0);

        auto mkChk = [&](const wchar_t *text, int id, int x, int y, int w, bool checked, bool bold = false)
        {
            HWND h = CreateWindowW(L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                x, y, w, 26, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
            SetWindowTheme(h, L"", L"");
            applyFont(h, bold ? g_app.fontBold : g_app.fontUi);
            CheckDlgButton(hwnd, id, checked ? BST_CHECKED : BST_UNCHECKED);
            return h;
        };

        mkChk(L"Fullscreen (F11)",           ID_CHK_FULLSCREEN, 40,  364, 175, g_app.cfg.fullscreen);
        mkChk(L"True 16:9 Widescreen (F9)",  ID_CHK_WIDESCREEN, 224, 364, 236, g_app.cfg.widescreen);
        mkChk(L"FXAA Anti-Aliasing",         ID_CHK_FXAA,       472, 364, 174, g_app.cfg.fxaa);
        mkChk(L"Bloom Glow",                 ID_CHK_BLOOM,      652, 364, 130, g_app.cfg.bloom);
        mkChk(L"Show FPS Counter (F10)",     ID_CHK_FPS,        40,  394, 230, g_app.cfg.showFps);
        mkChk(L"Skip Intro Movies",          ID_CHK_SKIP_INTRO, 280, 394, 210, g_app.cfg.skipIntro);

        // Card 3: HD Texture Pack & Modding (y=442..554)
        mkChk(L"Enable HD Texture Pack (./mods/textures/hd/)", ID_CHK_HD_TEX, 40, 480, 390, g_app.cfg.enableHdTextures, true);

        HWND hHdStat = CreateWindowW(L"STATIC", L"",
            WS_CHILD | WS_VISIBLE | SS_RIGHT | SS_ENDELLIPSIS,
            436, 482, 344, 24, hwnd, reinterpret_cast<HMENU>(ID_LBL_HD_STATUS), nullptr, nullptr);
        applyFont(hHdStat, g_app.fontUi);

        mkChk(L"Enable Custom Mods (./mods/)",                  ID_CHK_MODS,     40,  514, 280, g_app.cfg.enableMods);
        mkChk(L"Dump Original Textures (for pack creators)",    ID_CHK_DUMP_TEX, 336, 514, 420, g_app.cfg.dumpHdTextures);

        // Progress bar + status
        HWND hProg = CreateWindowExW(0, PROGRESS_CLASSW, nullptr, WS_CHILD | WS_VISIBLE | PBS_SMOOTH,
            24, 568, 772, 14, hwnd, reinterpret_cast<HMENU>(ID_PROGRESS), nullptr, nullptr);
        SetWindowTheme(hProg, L"", L"");
        SendMessageW(hProg, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
        SendMessageW(hProg, PBM_SETBKCOLOR, 0, static_cast<LPARAM>(kColCard));
        SendMessageW(hProg, PBM_SETBARCOLOR, 0, static_cast<LPARAM>(kColGold));

        HWND hLblProg = CreateWindowW(L"STATIC", L"Ready. Configure your settings and click PLAY!",
            WS_CHILD | WS_VISIBLE, 24, 588, 772, 22, hwnd, reinterpret_cast<HMENU>(ID_LBL_PROGRESS), nullptr, nullptr);
        applyFont(hLblProg, g_app.fontUi);

        // Bottom Action Buttons
        auto mkBtn = [&](const wchar_t *text, int id, int x, int y, int w, int h)
        {
            HWND b = CreateWindowW(L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
                x, y, w, h, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
            applyFont(b, id == ID_BTN_PLAY ? g_app.fontPlay : g_app.fontBold);
            return b;
        };

        mkBtn(L"HD Textures",          ID_BTN_HD_DIR,    24,  622, 136, 42);
        mkBtn(L"Mods Folder",          ID_BTN_MODS_DIR,  170, 622, 136, 42);
        mkBtn(L"Re-extract ISO",       ID_BTN_REEXTRACT, 316, 622, 146, 42);
        mkBtn(L"PLAY PAC-MAN WORLD 2", ID_BTN_PLAY,      516, 618, 280, 48);

        refreshHdStatus(hwnd);
        refreshIsoStatus(hwnd);
        return 0;
    }

    case WM_PAINT:
    {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{};
        GetClientRect(hwnd, &rc);
        FillRect(hdc, &rc, g_app.brBg);

        drawPacManBannerArt(hdc);
        drawCard(hdc, 24, 118, 772, 112, L"PS2 DISC IMAGE (EUROPE PAL — SCES_508.88)");
        drawCard(hdc, 24, 244, 772, 184, L"DISPLAY & GRAPHICS (OPENGL 3.3)");
        drawCard(hdc, 24, 442, 772, 112, L"HD TEXTURE PACK & MODDING");

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DRAWITEM:
    {
        const auto *dis = reinterpret_cast<const DRAWITEMSTRUCT *>(lp);
        if (dis && dis->CtlType == ODT_BUTTON)
        {
            drawOwnerButton(dis);
            return TRUE;
        }
        break;
    }

    case WM_CTLCOLORSTATIC:
    {
        HDC hdc = reinterpret_cast<HDC>(wp);
        HWND hCtrl = reinterpret_cast<HWND>(lp);
        const int id = GetDlgCtrlID(hCtrl);
        SetBkMode(hdc, OPAQUE);
        if (id == ID_LBL_PROGRESS)
        {
            SetTextColor(hdc, kColSubText);
            SetBkColor(hdc, kColBg);
            return reinterpret_cast<LRESULT>(g_app.brBg);
        }
        SetBkColor(hdc, kColCard);
        if (id == ID_LBL_ISO_STATUS)
        {
            SetTextColor(hdc, g_app.isoStatusState == 1 ? kColOk : (g_app.isoStatusState == 2 ? kColErr : kColWarn));
        }
        else if (id == ID_LBL_HD_STATUS)
        {
            SetTextColor(hdc, countHdTextureFiles(g_app.baseDir) > 0 ? kColOk : kColSubText);
        }
        else if (id == ID_CHK_HD_TEX)
        {
            SetTextColor(hdc, kColGold);
        }
        else
        {
            SetTextColor(hdc, kColText);
        }
        return reinterpret_cast<LRESULT>(g_app.brCard);
    }

    case WM_CTLCOLORBTN:
    {
        HDC hdc = reinterpret_cast<HDC>(wp);
        SetBkMode(hdc, OPAQUE);
        SetBkColor(hdc, kColCard);
        SetTextColor(hdc, kColText);
        return reinterpret_cast<LRESULT>(g_app.brCard);
    }

    case WM_CTLCOLOREDIT:
    {
        HDC hdc = reinterpret_cast<HDC>(wp);
        SetTextColor(hdc, kColText);
        SetBkColor(hdc, kColEditBg);
        return reinterpret_cast<LRESULT>(g_app.brEdit);
    }

    case WM_COMMAND:
    {
        const int id = LOWORD(wp);
        switch (id)
        {
        case ID_BTN_BROWSE:
            browseIso(hwnd);
            return 0;

        case ID_BTN_HD_DIR:
        {
            const fs::path hdDir = g_app.baseDir / "mods" / "textures" / "hd";
            std::error_code ec;
            fs::create_directories(hdDir, ec);
            ShellExecuteW(hwnd, L"open", hdDir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            refreshHdStatus(hwnd);
            return 0;
        }

        case ID_BTN_MODS_DIR:
        {
            const fs::path modsDir = g_app.baseDir / "mods";
            std::error_code ec;
            fs::create_directories(modsDir, ec);
            ShellExecuteW(hwnd, L"open", modsDir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            return 0;
        }

        case ID_BTN_REEXTRACT:
            startExtraction(hwnd, false);
            return 0;

        case ID_BTN_PLAY:
            if (!isGameDataReady(g_app.baseDir))
                startExtraction(hwnd, true);
            else if (launchGameProcess(hwnd))
                PostQuitMessage(0);
            return 0;
        }
        break;
    }

    case WM_EXTRACT_PROGRESS:
    {
        int pct = 0;
        std::wstring text;
        {
            std::lock_guard<std::mutex> lk(g_app.statusMutex);
            pct = g_app.progressPercent;
            text = g_app.progressText;
        }
        SendDlgItemMessageW(hwnd, ID_PROGRESS, PBM_SETPOS, pct, 0);
        SetDlgItemTextW(hwnd, ID_LBL_PROGRESS, text.c_str());
        return 0;
    }

    case WM_EXTRACT_DONE:
    {
        if (g_app.worker.joinable())
            g_app.worker.join();
        bool ok = false;
        std::wstring err;
        {
            std::lock_guard<std::mutex> lk(g_app.statusMutex);
            ok = g_app.extractSuccess;
            err = g_app.extractError;
        }
        refreshIsoStatus(hwnd);
        if (ok)
        {
            SendDlgItemMessageW(hwnd, ID_PROGRESS, PBM_SETPOS, 100, 0);
            SetDlgItemTextW(hwnd, ID_LBL_PROGRESS, L"Extraction complete! Ready to play.");
            if (g_app.launchAfterExtract && launchGameProcess(hwnd))
                PostQuitMessage(0);
        }
        else
        {
            SetDlgItemTextW(hwnd, ID_LBL_PROGRESS, (L"Extraction failed: " + err).c_str());
            MessageBoxW(hwnd, err.c_str(), L"Extraction Error", MB_OK | MB_ICONERROR);
        }
        return 0;
    }

    case WM_CLOSE:
        if (g_app.extracting.load())
        {
            g_app.cancelExtract = true;
            return 0;
        }
        readUiToConfig(hwnd, g_app.cfg);
        saveConfigs(g_app.baseDir, g_app.cfg);
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        if (g_app.worker.joinable())
            g_app.worker.join();
        if (g_app.fontUi) DeleteObject(g_app.fontUi);
        if (g_app.fontBold) DeleteObject(g_app.fontBold);
        if (g_app.fontSection) DeleteObject(g_app.fontSection);
        if (g_app.fontTitle) DeleteObject(g_app.fontTitle);
        if (g_app.fontPlay) DeleteObject(g_app.fontPlay);
        if (g_app.brBg) DeleteObject(g_app.brBg);
        if (g_app.brCard) DeleteObject(g_app.brCard);
        if (g_app.brEdit) DeleteObject(g_app.brEdit);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR lpCmdLine, int nCmdShow)
{
    if (lpCmdLine && wcsstr(lpCmdLine, L"--verify-iso") != nullptr)
    {
        int argc = 0;
        LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
        int rc = 2;
        if (argv && argc >= 3)
        {
            const auto res = iso9660::validateIso(fs::path(argv[2]));
            std::string msg = "ok=" + std::string(res.ok ? "1" : "0") +
                              " pal=" + std::string(res.isPmw2Pal ? "1" : "0") +
                              " boot=" + res.bootId +
                              " files=" + std::to_string(res.fileCount) +
                              " bytes=" + std::to_string(res.totalBytes) +
                              " err=" + res.error + "\n";
            if (AttachConsole(ATTACH_PARENT_PROCESS))
            {
                FILE *fp = nullptr;
                freopen_s(&fp, "CONOUT$", "w", stdout);
                std::fwrite(msg.data(), 1, msg.size(), stdout);
                std::fflush(stdout);
            }
            rc = (res.ok && res.isPmw2Pal) ? 0 : 1;
        }
        if (argv) LocalFree(argv);
        return rc;
    }

    SetProcessDPIAware();
    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icc);

    g_app.baseDir = getExecutableDir();
    loadConfigs(g_app.baseDir, g_app.cfg);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = wndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = L"PMW2LauncherWindow";
    RegisterClassExW(&wc);

    RECT rc{0, 0, kWinW, kWinH};
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&rc, style, FALSE);
    const int winW = rc.right - rc.left;
    const int winH = rc.bottom - rc.top;
    const int sx = (GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
    const int sy = (GetSystemMetrics(SM_CYSCREEN) - winH) / 2;

    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"Pac-Man World 2 — PC Port Launcher",
        style, sx, sy, winW, winH, nullptr, nullptr, hInst, nullptr);
    if (!hwnd)
        return 1;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG m{};
    while (GetMessageW(&m, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return static_cast<int>(m.wParam);
}
