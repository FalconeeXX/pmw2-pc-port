#include "pmw2_overlay.h"
#include "pmw2_graphics_config.h"
#include "pmw2_achievements.h"
#include "runtime/gs/pmw2_hd_textures.h"
#include "ps2_host_backend.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>

namespace pmw2_overlay
{
    namespace
    {
        constexpr int kGraphSamples = 90;
        std::array<float, kGraphSamples> g_frameMs{};
        int g_frameCursor = 0;

        int g_activeTab = 0; // 0 = Graphics & HD, 1 = Controls & Audio
        int g_selectedRow = 0;
        bool g_prevComboDown = false;
        double g_savedToastUntil = 0.0;
        bool g_savedToastOk = true;
        bool g_envInitChecked = false;
        bool g_loggedOpenOnce = false;

        // Pac-Man Arcade Palette (matches PMW2_Launcher.exe)
        constexpr Color kBgDark{12, 18, 40, 232};
        constexpr Color kPanelBg{18, 28, 60, 245};
        constexpr Color kBorderBlue{46, 98, 214, 255};
        constexpr Color kGold{255, 214, 0, 255};
        constexpr Color kCyan{76, 201, 240, 255};
        constexpr Color kGreen{110, 240, 140, 255};
        constexpr Color kRed{255, 100, 100, 255};
        constexpr Color kTextMain{238, 244, 255, 255};
        constexpr Color kTextMuted{152, 170, 206, 255};
        constexpr Color kRowHover{32, 52, 108, 255};
        constexpr Color kRowActive{42, 68, 138, 255};

        enum class ItemKind
        {
            Toggle,
            FloatSlider,
            IntStep,
            Action
        };

        struct MenuItem
        {
            const char *label;
            ItemKind kind;
            int id;
        };

        constexpr MenuItem kTab0Items[] = {
            {"True 16:9 Hor+ Widescreen", ItemKind::Toggle, 0},
            {"Camera FOV Scale", ItemKind::FloatSlider, 1},
            {"Bilinear Texture Filter", ItemKind::Toggle, 2},
            {"Anisotropic Filtering", ItemKind::IntStep, 3},
            {"Mipmaps", ItemKind::Toggle, 4},
            {"FXAA Anti-Aliasing", ItemKind::Toggle, 5},
            {"Emissive Bloom", ItemKind::Toggle, 6},
            {"Bloom Intensity", ItemKind::FloatSlider, 7},
            {"Color Vibrance", ItemKind::FloatSlider, 8},
            {"HD Texture Pack", ItemKind::Toggle, 9},
            {"Dump Textures (Modding)", ItemKind::Toggle, 10},
            {"Show Top FPS Bar (F10)", ItemKind::Toggle, 11},
        };

        constexpr MenuItem kTab1Items[] = {
            {"Master Audio Volume", ItemKind::FloatSlider, 100},
            {"360° Right-Stick Camera", ItemKind::Toggle, 101},
            {"Camera Sensitivity", ItemKind::FloatSlider, 102},
            {"Invert Camera X", ItemKind::Toggle, 103},
            {"Invert Camera Y", ItemKind::Toggle, 104},
            {"Controller Rumble (XInput)", ItemKind::Toggle, 105},
            {"Rumble Strength", ItemKind::FloatSlider, 106},
            {"Save Settings to pmw2_config.ini", ItemKind::Action, 107},
        };

        int nextAfValue(int cur, int dir)
        {
            static constexpr int kLevels[] = {1, 2, 4, 8, 16};
            int idx = 4;
            for (int i = 0; i < 5; ++i)
            {
                if (kLevels[i] == cur)
                {
                    idx = i;
                    break;
                }
            }
            idx = std::clamp(idx + dir, 0, 4);
            return kLevels[idx];
        }

        void adjustItem(int id, int dir, bool &stretchWidescreenRef, bool &bilinearFilterRef, bool &showFpsRef)
        {
            auto &c = pmw2_gfx::config();
            switch (id)
            {
            case 0:
            {
                const bool v = !c.trueWidescreen.load(std::memory_order_relaxed);
                c.trueWidescreen.store(v, std::memory_order_relaxed);
                stretchWidescreenRef = v;
                break;
            }
            case 1:
                c.fovScale.store(std::clamp(c.fovScale.load() + dir * 0.05f, 0.75f, 1.35f), std::memory_order_relaxed);
                break;
            case 2:
            {
                const bool v = !c.bilinearFilter.load(std::memory_order_relaxed);
                c.bilinearFilter.store(v, std::memory_order_relaxed);
                bilinearFilterRef = v;
                c.notifyTextureSettingsChanged();
                break;
            }
            case 3:
                c.anisotropicFiltering.store(nextAfValue(c.anisotropicFiltering.load(), dir), std::memory_order_relaxed);
                c.notifyTextureSettingsChanged();
                break;
            case 4:
                c.enableMipmaps.store(!c.enableMipmaps.load(), std::memory_order_relaxed);
                c.notifyTextureSettingsChanged();
                break;
            case 5:
                c.enableFxaa.store(!c.enableFxaa.load(), std::memory_order_relaxed);
                break;
            case 6:
                c.enableBloom.store(!c.enableBloom.load(), std::memory_order_relaxed);
                break;
            case 7:
                c.bloomIntensity.store(std::clamp(c.bloomIntensity.load() + dir * 0.05f, 0.0f, 1.0f), std::memory_order_relaxed);
                break;
            case 8:
                c.vibrance.store(std::clamp(c.vibrance.load() + dir * 0.04f, 0.0f, 0.60f), std::memory_order_relaxed);
                break;
            case 9:
                c.enableHdTextures.store(!c.enableHdTextures.load(), std::memory_order_relaxed);
                c.notifyTextureSettingsChanged();
                break;
            case 10:
                c.dumpHdTextures.store(!c.dumpHdTextures.load(), std::memory_order_relaxed);
                break;
            case 11:
                showFpsRef = !showFpsRef;
                break;
            case 100:
            {
                const float vol = std::clamp(c.audioVolume.load() + dir * 0.05f, 0.0f, 1.0f);
                c.audioVolume.store(vol, std::memory_order_relaxed);
                SetMasterVolume(vol);
                break;
            }
            case 101:
                c.rightStickCamera.store(!c.rightStickCamera.load(), std::memory_order_relaxed);
                break;
            case 102:
                c.cameraSensitivity.store(std::clamp(c.cameraSensitivity.load() + dir * 0.10f, 0.25f, 2.50f), std::memory_order_relaxed);
                break;
            case 103:
                c.cameraInvertX.store(!c.cameraInvertX.load(), std::memory_order_relaxed);
                break;
            case 104:
                c.cameraInvertY.store(!c.cameraInvertY.load(), std::memory_order_relaxed);
                break;
            case 105:
                c.enableRumble.store(!c.enableRumble.load(), std::memory_order_relaxed);
                break;
            case 106:
                c.rumbleStrength.store(std::clamp(c.rumbleStrength.load() + dir * 0.10f, 0.0f, 1.0f), std::memory_order_relaxed);
                break;
            case 107:
                g_savedToastOk = pmw2_gfx::saveConfigToIni();
                g_savedToastUntil = GetTime() + 2.5;
                break;
            default:
                break;
            }
        }

        std::string formatItemValue(int id, bool showFpsRef, float &outSlider01)
        {
            const auto &c = pmw2_gfx::config();
            outSlider01 = -1.0f;
            char buf[64];
            switch (id)
            {
            case 0: return c.trueWidescreen.load() ? "ON (16:9)" : "OFF (4:3)";
            case 1:
                outSlider01 = (c.fovScale.load() - 0.75f) / (1.35f - 0.75f);
                std::snprintf(buf, sizeof(buf), "%.2fx", c.fovScale.load());
                return buf;
            case 2: return c.bilinearFilter.load() ? "ON" : "OFF";
            case 3:
                std::snprintf(buf, sizeof(buf), "%dx", c.anisotropicFiltering.load());
                return buf;
            case 4: return c.enableMipmaps.load() ? "ON" : "OFF";
            case 5: return c.enableFxaa.load() ? "ON" : "OFF";
            case 6: return c.enableBloom.load() ? "ON" : "OFF";
            case 7:
                outSlider01 = c.bloomIntensity.load();
                std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(c.bloomIntensity.load() * 100.0f + 0.5f));
                return buf;
            case 8:
                outSlider01 = c.vibrance.load() / 0.60f;
                std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(c.vibrance.load() * 100.0f + 0.5f));
                return buf;
            case 9: return c.enableHdTextures.load() ? "ON" : "OFF";
            case 10: return c.dumpHdTextures.load() ? "ON" : "OFF";
            case 11: return showFpsRef ? "ON" : "OFF";
            case 100:
                outSlider01 = c.audioVolume.load();
                std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(c.audioVolume.load() * 100.0f + 0.5f));
                return buf;
            case 101: return c.rightStickCamera.load() ? "ON" : "OFF";
            case 102:
                outSlider01 = (c.cameraSensitivity.load() - 0.25f) / (2.50f - 0.25f);
                std::snprintf(buf, sizeof(buf), "%.2fx", c.cameraSensitivity.load());
                return buf;
            case 103: return c.cameraInvertX.load() ? "ON" : "OFF";
            case 104: return c.cameraInvertY.load() ? "ON" : "OFF";
            case 105: return c.enableRumble.load() ? "ON" : "OFF";
            case 106:
                outSlider01 = c.rumbleStrength.load();
                std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(c.rumbleStrength.load() * 100.0f + 0.5f));
                return buf;
            case 107: return "[SAVE]";
            default: return "";
            }
        }
    } // namespace

    bool isOpen()
    {
        return pmw2_gfx::config().overlayOpen.load(std::memory_order_acquire);
    }

    bool updateAndDraw(double guestHz, bool &stretchWidescreenRef, bool &bilinearFilterRef, bool &showFpsRef)
    {
        auto &c = pmw2_gfx::config();

        // Always record frame time for sparkline
        g_frameMs[g_frameCursor] = std::clamp(GetFrameTime() * 1000.0f, 0.5f, 50.0f);
        g_frameCursor = (g_frameCursor + 1) % kGraphSamples;

        if (!g_envInitChecked)
        {
            g_envInitChecked = true;
            if (const char *e = std::getenv("PMW2_TEST_OVERLAY"); e && e[0] != '0')
            {
                c.overlayOpen.store(true, std::memory_order_release);
                std::cout << "[PMW2][Overlay] Auto-opened via PMW2_TEST_OVERLAY=1" << std::endl;
            }
        }

        // Toggle via F1 or Gamepad (L3+R3 or Select+L1)
        bool togglePressed = IsKeyPressed(KEY_F1);
        bool comboDown = false;
        if (IsGamepadAvailable(0))
        {
            const bool l3r3 = IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_THUMB) &&
                              IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_THUMB);
            const bool selL1 = IsGamepadButtonDown(0, GAMEPAD_BUTTON_MIDDLE_LEFT) &&
                               IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_TRIGGER_1);
            comboDown = l3r3 || selL1;
        }
        if (comboDown && !g_prevComboDown)
            togglePressed = true;
        g_prevComboDown = comboDown;

        bool open = c.overlayOpen.load(std::memory_order_acquire);
        if (togglePressed)
        {
            open = !open;
            c.overlayOpen.store(open, std::memory_order_release);
            if (!g_loggedOpenOnce)
            {
                g_loggedOpenOnce = true;
                std::cout << "[PMW2][Overlay] Toggled open=" << (open ? 1 : 0) << std::endl;
            }
        }

        if (!open)
            return false;

        // Escape or Gamepad Circle/B closes overlay
        if (IsKeyPressed(KEY_ESCAPE) ||
            (IsGamepadAvailable(0) && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT)))
        {
            c.overlayOpen.store(false, std::memory_order_release);
            return false;
        }

        const MenuItem *items = (g_activeTab == 0) ? kTab0Items : kTab1Items;
        const int itemCount = (g_activeTab == 0) ? static_cast<int>(std::size(kTab0Items))
                                                 : static_cast<int>(std::size(kTab1Items));
        g_selectedRow = std::clamp(g_selectedRow, 0, itemCount - 1);

        // Tab switch (Tab / Q / E / Gamepad L1 / R1)
        if (IsKeyPressed(KEY_TAB) ||
            (IsGamepadAvailable(0) && (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_TRIGGER_1) ||
                                       IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_TRIGGER_1))))
        {
            g_activeTab = 1 - g_activeTab;
            g_selectedRow = 0;
            items = (g_activeTab == 0) ? kTab0Items : kTab1Items;
        }

        const int activeCount = (g_activeTab == 0) ? static_cast<int>(std::size(kTab0Items))
                                                   : static_cast<int>(std::size(kTab1Items));

        // Keyboard / Gamepad navigation
        const bool navUp = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) ||
                           (IsGamepadAvailable(0) && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_UP));
        const bool navDown = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S) ||
                             (IsGamepadAvailable(0) && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN));
        const bool navLeft = IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) ||
                             (IsGamepadAvailable(0) && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_LEFT));
        const bool navRight = IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) ||
                              (IsGamepadAvailable(0) && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT));
        const bool navAccept = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) ||
                               (IsGamepadAvailable(0) && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN));

        if (navUp)
            g_selectedRow = (g_selectedRow + activeCount - 1) % activeCount;
        if (navDown)
            g_selectedRow = (g_selectedRow + 1) % activeCount;
        if (navLeft)
            adjustItem(items[g_selectedRow].id, -1, stretchWidescreenRef, bilinearFilterRef, showFpsRef);
        if (navRight || navAccept)
            adjustItem(items[g_selectedRow].id, +1, stretchWidescreenRef, bilinearFilterRef, showFpsRef);

        // Layout
        const int sw = GetScreenWidth();
        const int sh = GetScreenHeight();
        const int panelW = std::min(720, sw - 40);
        const int panelH = std::min(620, sh - 40);
        const int px = (sw - panelW) / 2;
        const int py = (sh - panelH) / 2;

        // Dim backdrop
        DrawRectangle(0, 0, sw, sh, Color{4, 6, 16, 150});

        // Main arcade frame
        DrawRectangleRounded(Rectangle{static_cast<float>(px), static_cast<float>(py),
                                       static_cast<float>(panelW), static_cast<float>(panelH)},
                             0.025f, 8, kBgDark);
        DrawRectangleRoundedLinesEx(Rectangle{static_cast<float>(px), static_cast<float>(py),
                                              static_cast<float>(panelW), static_cast<float>(panelH)},
                                    0.025f, 8, 2.5f, kBorderBlue);

        // Header
        DrawText("PAC-MAN WORLD 2  //  IN-GAME SETTINGS", px + 22, py + 16, 22, kGold);
        DrawText("F1 / Esc: Close   |   Tab / L1-R1: Switch Tab   |   Mouse / D-Pad / Arrows",
                 px + 22, py + 44, 13, kTextMuted);

        // Tabs
        const int tabY = py + 68;
        const int tabW = (panelW - 56) / 2;
        const Vector2 mouse = GetMousePosition();
        const bool mouseClick = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

        const char *tabNames[2] = {"GRAPHICS & HD PACK", "CONTROLS & AUDIO"};
        for (int t = 0; t < 2; ++t)
        {
            Rectangle tr{static_cast<float>(px + 22 + t * (tabW + 12)), static_cast<float>(tabY),
                         static_cast<float>(tabW), 32.0f};
            const bool active = (g_activeTab == t);
            const bool hov = CheckCollisionPointRec(mouse, tr);
            if (hov && mouseClick)
            {
                g_activeTab = t;
                g_selectedRow = 0;
                items = (g_activeTab == 0) ? kTab0Items : kTab1Items;
            }
            DrawRectangleRounded(tr, 0.15f, 6, active ? kRowActive : (hov ? kRowHover : kPanelBg));
            DrawRectangleRoundedLinesEx(tr, 0.15f, 6, 1.5f, active ? kGold : kBorderBlue);
            DrawText(tabNames[t], static_cast<int>(tr.x) + 18, static_cast<int>(tr.y) + 8, 15,
                     active ? kGold : kTextMain);
        }

        // Items list
        const int listY = tabY + 44;
        const int rowH = 30;
        const int drawCount = (g_activeTab == 0) ? static_cast<int>(std::size(kTab0Items))
                                                 : static_cast<int>(std::size(kTab1Items));
        for (int i = 0; i < drawCount; ++i)
        {
            const MenuItem &it = items[i];
            Rectangle rr{static_cast<float>(px + 22), static_cast<float>(listY + i * rowH),
                         static_cast<float>(panelW - 44), static_cast<float>(rowH - 3)};
            const bool hov = CheckCollisionPointRec(mouse, rr);
            if (hov)
                g_selectedRow = i;
            const bool sel = (g_selectedRow == i);

            DrawRectangleRounded(rr, 0.12f, 4, sel ? kRowActive : kPanelBg);
            if (sel)
                DrawRectangle(static_cast<int>(rr.x), static_cast<int>(rr.y), 4, static_cast<int>(rr.height), kGold);

            DrawText(it.label, static_cast<int>(rr.x) + 14, static_cast<int>(rr.y) + 6, 15,
                     it.kind == ItemKind::Action ? kGold : kTextMain);

            float slider01 = -1.0f;
            const std::string valStr = formatItemValue(it.id, showFpsRef, slider01);

            if (slider01 >= 0.0f)
            {
                Rectangle bar{rr.x + rr.width - 210.0f, rr.y + 9.0f, 125.0f, 9.0f};
                DrawRectangleRec(bar, Color{10, 16, 34, 255});
                DrawRectangle(static_cast<int>(bar.x), static_cast<int>(bar.y),
                              static_cast<int>(bar.width * std::clamp(slider01, 0.0f, 1.0f)),
                              static_cast<int>(bar.height), kCyan);
                DrawRectangleLinesEx(bar, 1.0f, kBorderBlue);

                if (hov && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && mouse.x >= bar.x - 6.0f && mouse.x <= bar.x + bar.width + 6.0f)
                {
                    const float t = std::clamp((mouse.x - bar.x) / bar.width, 0.0f, 1.0f);
                    if (it.id == 1)
                        c.fovScale.store(0.75f + t * 0.60f, std::memory_order_relaxed);
                    else if (it.id == 7)
                        c.bloomIntensity.store(t, std::memory_order_relaxed);
                    else if (it.id == 8)
                        c.vibrance.store(t * 0.60f, std::memory_order_relaxed);
                    else if (it.id == 100)
                    {
                        c.audioVolume.store(t, std::memory_order_relaxed);
                        SetMasterVolume(t);
                    }
                    else if (it.id == 102)
                        c.cameraSensitivity.store(0.25f + t * 2.25f, std::memory_order_relaxed);
                    else if (it.id == 106)
                        c.rumbleStrength.store(t, std::memory_order_relaxed);
                }
            }
            else if (hov && mouseClick)
            {
                adjustItem(it.id, +1, stretchWidescreenRef, bilinearFilterRef, showFpsRef);
            }

            const Color valCol = (valStr.rfind("ON", 0) == 0) ? kGreen
                               : (valStr.rfind("OFF", 0) == 0) ? kTextMuted
                                                               : kGold;
            DrawText(valStr.c_str(), static_cast<int>(rr.x + rr.width) - 78, static_cast<int>(rr.y) + 6, 15, valCol);
        }

        // Bottom telemetry bar (FPS graph + HD Texture Pack counts + RecompAchievements)
        const int footY = py + panelH - 122;
        DrawLine(px + 20, footY, px + panelW - 20, footY, kBorderBlue);

        char statsBuf[160];
        std::snprintf(statsBuf, sizeof(statsBuf), "Display: %d FPS   |   Game: %.1f/50 Hz   |   HD Pack: %zu indexed, %zu loaded, %zu dumped",
                      GetFPS(), guestHz,
                      pmw2_hd_tex::indexedReplacementCount(),
                      pmw2_hd_tex::loadedReplacementCount(),
                      pmw2_hd_tex::dumpedTextureCount());
        DrawText(statsBuf, px + 22, footY + 10, 14, kCyan);

        // RecompAchievements status
        const bool achConn = pmw2_achievements::isConnected();
        const bool achCasual = pmw2_achievements::isCasualMode();
        const std::string presence = pmw2_achievements::currentPresence();
        char achBuf[160];
        std::snprintf(achBuf, sizeof(achBuf), "Achievements: %s%s   |   %s",
                      achConn ? "Connected" : "Offline",
                      achConn ? (achCasual ? " [Casual]" : " [Ranked]") : "",
                      presence.c_str());
        DrawText(achBuf, px + 22, footY + 30, 14, achConn ? kGreen : kTextMuted);

        // Rolling 90-frame sparkline graph
        const int gx = px + 22;
        const int gy = footY + 52;
        const int gw = panelW - 220;
        const int gh = 54;
        DrawRectangle(gx, gy, gw, gh, Color{8, 12, 26, 255});
        DrawRectangleLines(gx, gy, gw, gh, kBorderBlue);
        const float barW = static_cast<float>(gw) / static_cast<float>(kGraphSamples);
        for (int i = 0; i < kGraphSamples; ++i)
        {
            const float ms = g_frameMs[(g_frameCursor + i) % kGraphSamples];
            const float norm = std::clamp(ms / 33.3f, 0.04f, 1.0f);
            const int bh = static_cast<int>(norm * (gh - 4));
            const Color col = (ms <= 18.0f) ? kGreen : (ms <= 26.0f) ? kGold : kRed;
            DrawRectangle(gx + static_cast<int>(i * barW), gy + gh - 2 - bh,
                          std::max(1, static_cast<int>(barW) - 1), bh, col);
        }
        DrawText("Frame Time (0..33ms)", gx + 6, gy + 4, 12, kTextMuted);

        // Quick Save button on bottom right
        Rectangle saveBtn{static_cast<float>(px + panelW - 182), static_cast<float>(gy + 8), 160.0f, 38.0f};
        const bool saveHov = CheckCollisionPointRec(mouse, saveBtn);
        if (saveHov && mouseClick)
        {
            g_savedToastOk = pmw2_gfx::saveConfigToIni();
            g_savedToastUntil = GetTime() + 2.5;
        }
        DrawRectangleRounded(saveBtn, 0.2f, 6, saveHov ? kGold : Color{214, 174, 0, 255});
        DrawText("SAVE INI", static_cast<int>(saveBtn.x) + 42, static_cast<int>(saveBtn.y) + 10, 16, Color{12, 18, 40, 255});

        if (GetTime() < g_savedToastUntil)
        {
            DrawText(g_savedToastOk ? "Saved pmw2_config.ini!" : "Save failed!",
                     static_cast<int>(saveBtn.x) + 6, static_cast<int>(saveBtn.y) - 18, 13,
                     g_savedToastOk ? kGreen : kRed);
        }

        return true;
    }
} // namespace pmw2_overlay
