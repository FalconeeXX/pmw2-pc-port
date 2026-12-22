# Pac-Man World 2 — Native PC Port (Windows x64)

Native Windows PC port of **Pac-Man World 2 (Europe PAL, `SCES_508.88`)**, built with static PS2 recompilation (`PS2Recomp`), OpenGL 3.3 hardware rendering, full PAL 50 Hz `.PSS` FMV & audio support, and custom modding.

> **Legal Notice:** This repository contains **zero** copyrighted game assets, ISOs, BIOS files, or retail binaries. You must supply your own legally obtained PS2 disc image (`SCES_508.88`).

## Requirements
- Windows 10 or 11 x64 and a GPU with OpenGL 3.3
- A processor with AVX2 and FMA (Intel Core 4th generation, AMD Ryzen, or newer)
- Your own European PAL disc image

## Quick Start

1. Download the latest release (or build from source) so you have `PMW2_Launcher.exe`, `ps2EntryRunner.exe`, and the runtime DLLs in the same folder.
2. Run **`PMW2_Launcher.exe`**.
3. Click **Browse ISO...** and select your **Pac-Man World 2 (Europe PAL — `SCES_508.88`)** `.iso` file.
4. Choose your resolution, 3D internal scale (`1x` native / `2x` default / `3x` / `4x`), fullscreen/widescreen and mod options.
5. Click **Play Pac-Man World 2**.
   - On first launch, the launcher automatically validates `SCES_508.88` and extracts your ISO into `.\game_data\`.
   - On subsequent launches, the game starts immediately and passes your ISO path to the runtime via `PS2X_CD_IMAGE` for full CD audio (`AUDIO.IRX`).

## Hotkeys In-Game
- **F11** or **Alt + Enter**: Toggle Fullscreen
- **F9**: Toggle 16:9 Widescreen Stretch
- **F10**: Toggle FPS Counter
- **F8**: Lock/unlock mouse cursor for 360° mouse-look (or hold **Right Mouse Button** to drag-look)

## Keyboard & Mouse Controls (v1.2.5+)
| Action | Keys |
| :--- | :--- |
| Move | `W A S D` / Arrow keys |
| Jump (Cross) | `Space` / `X` |
| Rev-Roll / Flip-Kick (Square) | `Left Shift` / `Left Click` / `F` / `Z` |
| Butt-Bounce / Back (Circle) | `Left Ctrl` / `C` / `Backspace` |
| Triangle | `R` / `V` |
| Camera left / right (L1 / R1) | `Q` / `E` |
| Center camera | `Middle Click` |
| L2 / R2 | `Left Alt` or `1` / `Right Shift` or `2` |
| Pause (Start) / Select | `Esc` or `Enter` / `Tab` |
| 360° camera | Mouse (`F8` lock or hold `Right Click`) |

## Changelog
- **v1.3.0** - Fixed a rare freeze where the picture stopped while music kept playing, and a rare endless loading screen. Both came from guest code being interrupted at the wrong moment. Restored missing or empty textures and the shadows under Pac-Man, enemies and objects. Fixed render-to-texture coordinates, depth rounding and thin lines around cutouts. Solid black areas in 16-bit textures are now opaque, so the museum no longer shows the previous picture around the edges of the next one. Fixed memory use that kept growing while the window was minimised. The renderer no longer depends on driver-specific behaviour for dithering, texel edges and mipmap selection, and it reports incomplete framebuffers in the log. The first recognised gamepad is used even when another device is listed before it, vibration goes to the right XInput pad, and Alt+Enter no longer pauses the game. The game starts from any folder, including paths with non-Latin characters, warns if it cannot save there, and explains the problem on processors without AVX2 and FMA. On ultrawide and 16:10 screens the window no longer opens with its title bar off screen. Laptops with two GPUs now ask for the dedicated one. When upgrading from the OpenGL refresh of v1.2.9, update `ps2EntryRunner.exe` and `recomplauncher.json`. Keep your saves and configuration.
- **v1.2.9 (Windows refresh)** - Replace both `PMW2_Launcher.exe` and `ps2EntryRunner.exe` when upgrading. OpenGL 3.3 is required. The runner ignores legacy software settings, and the launcher resets `gpu_backend` to 1 when saving. If graphics initialization fails, an error explains how to check the driver and GPU. The window limit stays at 60 FPS or your lower target even when VSync is disabled.
- **v1.2.9** - Fixed missing ghost faces in two mazes and a texture overwrite in the treetops. The OpenGL renderer now keeps draws with different palette and alpha settings separate and reuses command buffers. F10 shows updated frames presented by OpenGL (Render), PAL game ticks (Game) and window presentations (Window). A 60 FPS window limit leaves the game clock at 50 Hz.
- **v1.2.8** - Fixed stale filtering when a cached PS2 texture switches between nearest and linear sampling. HD replacements keep their existing filtering settings.
- **v1.2.7** — Fixed mouse orbit when the native camera smoothing vector is zero. Isolated OpenGL texture and video uploads, corrected command queue access and increased gameplay audio buffering slightly.
- **v1.2.6** — Movie audio follows the video timestamps. Fixed a texture cache issue when a PS2 texture spans multiple VRAM pages.
- **v1.2.5** — Fixed corrupted/invisible textures (Level 2 *The Bear Basics*: bear, crates; palette/CLUT cache rewrite in the OpenGL renderer), protection against a scratch-buffer upload overwriting graphics palettes, adaptive audio resampling for FMV and gameplay, classic PC keyboard layout and 360° mouse camera.

## Features
- Native OpenGL 3.3 hardware renderer with 1x–4x internal resolution scaling
- Full `.PSS` intro & cutscene playback (`LOGO.PSS`, `INTRO.PSS`, in-game movies) with 1:1 PAL 50 Hz A/V sync
- Full SPU2 + `AUDIO.IRX` 48 kHz BGM and SFX playback
- Native controller support (DualSense / DualShock 4 / XInput) + Keyboard
- Loose-file and custom `.RAR` modding in `./mods/` (see `MODDING_GUIDE.md`)

## Building the Launcher
```bat
launcher\build_launcher.bat
```
Outputs `PMW2_Launcher.exe` (statically linked Win32 executable, zero extra DLL dependencies).
