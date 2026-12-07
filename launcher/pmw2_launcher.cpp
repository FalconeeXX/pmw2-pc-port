#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>

#include "iso9660.h"

#include <atomic>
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

constexpr int kWinW = 640;
constexpr int kWinH = 490;

constexpr int ID_EDIT_ISO = 101;
constexpr int ID_BTN_BROWSE = 102;
constexpr int ID_LBL_ISO_STATUS = 103;
constexpr int ID_COMBO_RES = 104;
constexpr int ID_COMBO_SCALE = 105;
constexpr int ID_CHK_FULLSCREEN = 106;
constexpr int ID_CHK_WIDESCREEN = 107;
constexpr int ID_CHK_FPS = 108;
constexpr int ID_CHK_SKIP_INTRO = 109;
constexpr int ID_CHK_MODS = 110;
constexpr int ID_PROGRESS = 111;
constexpr int ID_LBL_PROGRESS = 112;
constexpr int ID_BTN_PLAY = 113;
constexpr int ID_BTN_REEXTRACT = 114;
constexpr int ID_BTN_MODS_DIR = 115;

constexpr UINT WM_EXTRACT_PROGRESS = WM_APP + 1;
constexpr UINT WM_EXTRACT_DONE = WM_APP + 2;

struct ResolutionOption
{
    const wchar_t *label;
    int width;
    int height;
};

static constexpr ResolutionOption kResolutions[] = {
    {L"1280 x 720 (HD)", 1280, 720},
    {L"1920 x 1080 (Full HD)", 1920, 1080},
    {L"2560 x 1440 (2K QHD)", 2560, 1440},
    {L"3840 x 2160 (4K UHD)", 3840, 2160},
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
};

struct AppState
{
    HWND hwnd = nullptr;
    HFONT fontUi = nullptr;
    HFONT fontTitle = nullptr;
    HFONT fontBold = nullptr;
    fs::path baseDir;
    LauncherConfig cfg;
    bool isoValid = false;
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
                else if (k == "widescreen_stretch") cfg.widescreen = (std::stoi(v) != 0);
                else if (k == "show_fps") cfg.showFps = (std::stoi(v) != 0);
                else if (k == "skip_intro_movies") cfg.skipIntro = (std::stoi(v) != 0);
                else if (k == "enable_mods") cfg.enableMods = (std::stoi(v) != 0);
            }
            catch (...) {}
        }
    }
}

void saveConfigs(const fs::path &baseDir, const LauncherConfig &cfg)
{
    // Save pmw2_launcher.ini
    {
        std::ofstream out(baseDir / "pmw2_launcher.ini", std::ios::trunc);
        out << "# Pac-Man World 2 PC Port Launcher Settings\n";
        out << "iso_path = " << wideToUtf8(cfg.isoPath) << "\n";
    }

    // Update pmw2_config.ini (preserving unknown keys/comments if file exists)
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

    cfg.fullscreen = (IsDlgButtonChecked(hwnd, ID_CHK_FULLSCREEN) == BST_CHECKED);
    cfg.widescreen = (IsDlgButtonChecked(hwnd, ID_CHK_WIDESCREEN) == BST_CHECKED);
    cfg.showFps = (IsDlgButtonChecked(hwnd, ID_CHK_FPS) == BST_CHECKED);
    cfg.skipIntro = (IsDlgButtonChecked(hwnd, ID_CHK_SKIP_INTRO) == BST_CHECKED);
    cfg.enableMods = (IsDlgButtonChecked(hwnd, ID_CHK_MODS) == BST_CHECKED);
}

void refreshIsoStatus(HWND hwnd)
{
    readUiToConfig(hwnd, g_app.cfg);
    const bool ready = isGameDataReady(g_app.baseDir);
    if (g_app.cfg.isoPath.empty())
    {
        g_app.isoValid = false;
        SetDlgItemTextW(hwnd, ID_LBL_ISO_STATUS,
            ready ? L"Status: game_data found, but select your PS2 PAL ISO for full CD audio."
                  : L"Status: Please select your Pac-Man World 2 (Europe PAL, SCES_508.88) PS2 ISO.");
    }
    else
    {
        const auto val = iso9660::validateIso(fs::path(g_app.cfg.isoPath));
        g_app.isoValid = val.ok && val.isPmw2Pal;
        if (g_app.isoValid)
        {
            std::wstringstream ss;
            ss << L"Status: Valid Pac-Man World 2 PAL (SCES_508.88) — "
               << val.fileCount << L" files (" << (val.totalBytes / (1024 * 1024)) << L" MB). "
               << (ready ? L"Ready to play!" : L"Will extract on Play.");
            SetDlgItemTextW(hwnd, ID_LBL_ISO_STATUS, ss.str().c_str());
        }
        else
        {
            std::wstring msg = L"Status: " + utf8ToWide(val.error);
            SetDlgItemTextW(hwnd, ID_LBL_ISO_STATUS, msg.c_str());
        }
    }

    const bool busy = g_app.extracting.load();
    EnableWindow(GetDlgItem(hwnd, ID_BTN_PLAY), !busy && (g_app.isoValid || ready));
    EnableWindow(GetDlgItem(hwnd, ID_BTN_REEXTRACT), !busy && g_app.isoValid);
    EnableWindow(GetDlgItem(hwnd, ID_BTN_BROWSE), !busy);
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

    // Pass selected ISO via PS2X_CD_IMAGE so AUDIO.IRX always finds the user's ISO regardless of filename/location.
    if (!g_app.cfg.isoPath.empty() && fs::is_regular_file(g_app.cfg.isoPath))
        SetEnvironmentVariableW(L"PS2X_CD_IMAGE", g_app.cfg.isoPath.c_str());

    // Ensure runtime DLL directory is on PATH if running from dev build tree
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

LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        g_app.hwnd = hwnd;
        g_app.fontUi = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        g_app.fontBold = CreateFontW(-14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        g_app.fontTitle = CreateFontW(-22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                      OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");

        HWND hTitle = CreateWindowW(L"STATIC", L"Pac-Man World 2 — Native PC Port Launcher",
            WS_CHILD | WS_VISIBLE, 20, 16, 580, 30, hwnd, nullptr, nullptr, nullptr);
        applyFont(hTitle, g_app.fontTitle);

        HWND hSub = CreateWindowW(L"STATIC", L"Select your own legal PS2 Europe PAL (SCES_508.88) ISO. Zero copyrighted assets are included.",
            WS_CHILD | WS_VISIBLE, 20, 48, 590, 20, hwnd, nullptr, nullptr, nullptr);
        applyFont(hSub, g_app.fontUi);

        // ISO Group
        HWND hGrpIso = CreateWindowW(L"BUTTON", L" PS2 Disc Image (SCES_508.88) ",
            WS_CHILD | WS_VISIBLE | BS_GROUPBOX, 20, 78, 584, 96, hwnd, nullptr, nullptr, nullptr);
        applyFont(hGrpIso, g_app.fontBold);

        HWND hEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", g_app.cfg.isoPath.c_str(),
            WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_READONLY, 34, 104, 446, 26, hwnd, reinterpret_cast<HMENU>(ID_EDIT_ISO), nullptr, nullptr);
        applyFont(hEdit, g_app.fontUi);

        HWND hBrowse = CreateWindowW(L"BUTTON", L"Browse ISO...",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 488, 103, 102, 28, hwnd, reinterpret_cast<HMENU>(ID_BTN_BROWSE), nullptr, nullptr);
        applyFont(hBrowse, g_app.fontUi);

        HWND hIsoStat = CreateWindowW(L"STATIC", L"",
            WS_CHILD | WS_VISIBLE, 34, 140, 556, 24, hwnd, reinterpret_cast<HMENU>(ID_LBL_ISO_STATUS), nullptr, nullptr);
        applyFont(hIsoStat, g_app.fontUi);

        // Settings Group
        HWND hGrpCfg = CreateWindowW(L"BUTTON", L" Display & Game Settings ",
            WS_CHILD | WS_VISIBLE | BS_GROUPBOX, 20, 186, 584, 152, hwnd, nullptr, nullptr, nullptr);
        applyFont(hGrpCfg, g_app.fontBold);

        HWND hLblRes = CreateWindowW(L"STATIC", L"Resolution:", WS_CHILD | WS_VISIBLE, 34, 216, 90, 22, hwnd, nullptr, nullptr, nullptr);
        applyFont(hLblRes, g_app.fontUi);
        HWND hComboRes = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
            126, 212, 190, 160, hwnd, reinterpret_cast<HMENU>(ID_COMBO_RES), nullptr, nullptr);
        applyFont(hComboRes, g_app.fontUi);
        int selectedRes = 1;
        for (int i = 0; i < static_cast<int>(std::size(kResolutions)); ++i)
        {
            SendMessageW(hComboRes, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(kResolutions[i].label));
            if (kResolutions[i].width == g_app.cfg.width && kResolutions[i].height == g_app.cfg.height)
                selectedRes = i;
        }
        SendMessageW(hComboRes, CB_SETCURSEL, selectedRes, 0);

        HWND hLblScale = CreateWindowW(L"STATIC", L"3D Scale:", WS_CHILD | WS_VISIBLE, 342, 216, 70, 22, hwnd, nullptr, nullptr, nullptr);
        applyFont(hLblScale, g_app.fontUi);
        HWND hComboScale = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
            416, 212, 174, 160, hwnd, reinterpret_cast<HMENU>(ID_COMBO_SCALE), nullptr, nullptr);
        applyFont(hComboScale, g_app.fontUi);
        const wchar_t *scales[] = {L"1x (PS2 Native)", L"2x (HD Recommended)", L"3x (2K Sharp)", L"4x (4K Ultra)"};
        for (auto *sc : scales)
            SendMessageW(hComboScale, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(sc));
        SendMessageW(hComboScale, CB_SETCURSEL, std::clamp(g_app.cfg.gpuScale - 1, 0, 3), 0);

        auto mkChk = [&](const wchar_t *text, int id, int x, int y, int w, bool checked)
        {
            HWND h = CreateWindowW(L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                x, y, w, 24, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
            applyFont(h, g_app.fontUi);
            CheckDlgButton(hwnd, id, checked ? BST_CHECKED : BST_UNCHECKED);
        };
        mkChk(L"Fullscreen (F11 / Alt+Enter)", ID_CHK_FULLSCREEN, 34, 254, 240, g_app.cfg.fullscreen);
        mkChk(L"Widescreen 16:9 (F9)", ID_CHK_WIDESCREEN, 342, 254, 230, g_app.cfg.widescreen);
        mkChk(L"Show FPS Counter (F10)", ID_CHK_FPS, 34, 286, 240, g_app.cfg.showFps);
        mkChk(L"Skip Intro Movies", ID_CHK_SKIP_INTRO, 342, 286, 230, g_app.cfg.skipIntro);
        mkChk(L"Enable Custom Mods (./mods/)", ID_CHK_MODS, 34, 314, 260, g_app.cfg.enableMods);

        // Progress bar
        HWND hProg = CreateWindowExW(0, PROGRESS_CLASSW, nullptr, WS_CHILD | WS_VISIBLE | PBS_SMOOTH,
            20, 352, 584, 20, hwnd, reinterpret_cast<HMENU>(ID_PROGRESS), nullptr, nullptr);
        SendMessageW(hProg, PBM_SETRANGE, 0, MAKELPARAM(0, 100));

        HWND hLblProg = CreateWindowW(L"STATIC", L"Ready.", WS_CHILD | WS_VISIBLE,
            20, 376, 584, 20, hwnd, reinterpret_cast<HMENU>(ID_LBL_PROGRESS), nullptr, nullptr);
        applyFont(hLblProg, g_app.fontUi);

        // Action buttons
        HWND hModsBtn = CreateWindowW(L"BUTTON", L"Open Mods Folder",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 20, 408, 140, 36, hwnd, reinterpret_cast<HMENU>(ID_BTN_MODS_DIR), nullptr, nullptr);
        applyFont(hModsBtn, g_app.fontUi);

        HWND hReextBtn = CreateWindowW(L"BUTTON", L"Re-extract ISO",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 170, 408, 130, 36, hwnd, reinterpret_cast<HMENU>(ID_BTN_REEXTRACT), nullptr, nullptr);
        applyFont(hReextBtn, g_app.fontUi);

        HWND hPlayBtn = CreateWindowW(L"BUTTON", L"Play Pac-Man World 2",
            WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 384, 404, 220, 42, hwnd, reinterpret_cast<HMENU>(ID_BTN_PLAY), nullptr, nullptr);
        applyFont(hPlayBtn, g_app.fontBold);

        refreshIsoStatus(hwnd);
        return 0;
    }

    case WM_COMMAND:
    {
        const int id = LOWORD(wp);
        switch (id)
        {
        case ID_BTN_BROWSE:
            browseIso(hwnd);
            return 0;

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
        if (g_app.fontTitle) DeleteObject(g_app.fontTitle);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR lpCmdLine, int nCmdShow)
{
    // Headless CLI verification hook: PMW2_Launcher.exe --verify-iso "<path>"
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

    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icc);

    g_app.baseDir = getExecutableDir();
    loadConfigs(g_app.baseDir, g_app.cfg);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = wndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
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
