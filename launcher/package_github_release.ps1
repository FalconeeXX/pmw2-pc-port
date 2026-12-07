param(
    [string]$Version = "v1.0"
)

$ErrorActionPreference = "Stop"
$env:PATH = "E:\DevTools\git\cmd;E:\DevTools\llvm-mingw\llvm-mingw-20261117-ucrt-x86_64\bin;" + $env:PATH

$root = "E:\Games\PS2\PC-Ports\pmw2-pc"
$buildDir = Join-Path $root "PS2Recomp\build\ps2xRuntime"
$outRoot = Join-Path $root "github_upload"
$repoDir = Join-Path $outRoot "repo"
$relName = "PacManWorld2-PC-Port-$Version-Win64"
$relDir = Join-Path $outRoot $relName
$zipPath = Join-Path $outRoot "$relName.zip"

# Exact transitive non-system DLL closure of ps2EntryRunner.exe
$runtimeDlls = @(
    "avcodec-61.dll",
    "avutil-59.dll",
    "brotlicommon.dll",
    "brotlidec.dll",
    "brotlienc.dll",
    "jxl.dll",
    "jxl_cms.dll",
    "jxl_threads.dll",
    "libc++.dll",
    "libsharpyuv.dll",
    "libunwind.dll",
    "libwebp.dll",
    "libwebpmux.dll",
    "swresample-5.dll",
    "swscale-8.dll",
    "zlib1.dll"
)

# Clean previous staging
if (Test-Path $outRoot) { Remove-Item $outRoot -Recurse -Force }
New-Item -ItemType Directory -Path $repoDir, (Join-Path $repoDir "launcher"), (Join-Path $repoDir "runtime_patches"), $relDir, (Join-Path $relDir "mods") -Force | Out-Null

# ---------------------------------------------------------------------------
# 1. Populate clean GitHub Repository (zero copyrighted game assets/binaries)
# ---------------------------------------------------------------------------
Copy-Item (Join-Path $root "README_GITHUB.md") (Join-Path $repoDir "README.md")
Copy-Item (Join-Path $root "MODDING_GUIDE.md") (Join-Path $repoDir "MODDING_GUIDE.md")
Copy-Item (Join-Path $root ".gitignore") (Join-Path $repoDir ".gitignore")
Copy-Item (Join-Path $root "pmw2_config.ini") (Join-Path $repoDir "pmw2_config.ini")
Copy-Item (Join-Path $root "pmw2_config.toml") (Join-Path $repoDir "pmw2_config.toml")
Copy-Item (Join-Path $root "recomplauncher.json") (Join-Path $repoDir "recomplauncher.json")

$launcherFiles = @(
    "iso9660.h",
    "pmw2_launcher.cpp",
    "pmw2_launcher.manifest",
    "pmw2_launcher.rc",
    "build_launcher.bat",
    "package_github_release.ps1"
)
foreach ($lf in $launcherFiles) {
    Copy-Item (Join-Path $root "launcher\$lf") (Join-Path $repoDir "launcher\$lf")
}

# Generate MIT License for launcher/docs/config
@'
MIT License

Copyright (c) 2026 Pac-Man World 2 PC Port Contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

---
Legal Notice:
Pac-Man World 2 is a trademark of Bandai Namco Entertainment Inc.
This project is an independent, non-commercial technical preservation port and
contains NO copyrighted game assets, ISOs, BIOS files, or retail game data.
Users must supply their own legally obtained PS2 Europe PAL (SCES_508.88) ISO.
'@ | Set-Content (Join-Path $repoDir "LICENSE") -Encoding UTF8

# Export clean PS2Recomp runtime patch (excluding recompiled game code in src/runner/)
$patchFile = Join-Path $repoDir "runtime_patches\ps2recomp_pmw2.patch"
git -C (Join-Path $root "PS2Recomp") diff -- . ":(exclude)ps2xRuntime/src/runner/*" | Set-Content $patchFile -Encoding UTF8

# Also copy custom untracked runtime files (OpenGL 3.3 backend, VU1 JIT, logger, modding)
$extraRuntimeDir = Join-Path $repoDir "runtime_patches\extra_files"
New-Item -ItemType Directory -Path $extraRuntimeDir -Force | Out-Null
$extraFiles = @(
    "ps2xRuntime\include\pmw2_logger.h",
    "ps2xRuntime\include\pmw2_modding.h",
    "ps2xRuntime\include\pmw2_perf_tap.h",
    "ps2xRuntime\include\runtime\gs\gs_gl_backend.h",
    "ps2xRuntime\src\lib\gs\gs_gl_backend.cpp",
    "ps2xRuntime\src\lib\vu\ps2_vu1_jit.h"
)
foreach ($ef in $extraFiles) {
    $src = Join-Path $root "PS2Recomp\$ef"
    $dst = Join-Path $extraRuntimeDir $ef
    New-Item -ItemType Directory -Path (Split-Path $dst -Parent) -Force | Out-Null
    Copy-Item $src $dst
}

# Create step-by-step GitHub upload guide (in outRoot, outside git repo)
@"
# Guida Rapida al Caricamento su GitHub

Tutto e' gia' pronto in questa cartella (`E:\Games\PS2\PC-Ports\pmw2-pc\github_upload\`):
- `repo\` -> Repository Git gia' inizializzato (`main`, commit iniziale pronto, **0 asset coperti da copyright**).
- `$relName.zip` -> Pacchetto standalone Windows x64 pronto da allegare alla **GitHub Release** (`PMW2_Launcher.exe` + `ps2EntryRunner.exe` + 16 DLL runtime + config/guide, **0 file del gioco**).

## 1. Crea il Repository su GitHub
1. Vai su https://github.com/new
2. Scegli un nome (es. `pmw2-pc-port`), lascialo **vuoto** (non aggiungere README/LICENSE/.gitignore perche' ci sono gia').
3. Clicca **Create repository**.

## 2. Carica il codice del Repository
Apri PowerShell ed esegui (sostituendo `<TUO_USERNAME>`):
```powershell
cd E:\Games\PS2\PC-Ports\pmw2-pc\github_upload\repo
git remote add origin https://github.com/<TUO_USERNAME>/pmw2-pc-port.git
git push -u origin main
```

## 3. Pubblica la Release con il Launcher + Runner (.zip)
1. Nel tuo repository su GitHub vai su **Releases** -> **Create a new release**.
2. Tag: `$Version` — Titolo: `Pac-Man World 2 Native PC Port $Version (Windows x64)`.
3. Trascina il file:
   `E:\Games\PS2\PC-Ports\pmw2-pc\github_upload\$relName.zip`
   nell'area **Attach binaries**.
4. Clicca **Publish release**.

Chiunque scarichera' lo `.zip`, aprira' `PMW2_Launcher.exe`, selezionera' la propria ISO PS2 PAL (`SCES_508.88`) e giochera' subito!
"@ | Set-Content (Join-Path $outRoot "GITHUB_UPLOAD_GUIDE.md") -Encoding UTF8

# Initialize clean git repo in $repoDir
Push-Location $repoDir
git init -b main | Out-Null
git config user.name "PMW2-Port-Author"
git config user.email "pmw2-port@users.noreply.github.com"
git add -A
git commit -m "Initial release: Pac-Man World 2 Native PC Port & ISO Launcher ($Version)" | Out-Null
Pop-Location

# ---------------------------------------------------------------------------
# 2. Populate Standalone Windows x64 Release Folder & Zip
# ---------------------------------------------------------------------------
Copy-Item (Join-Path $root "PMW2_Launcher.exe") $relDir
Copy-Item (Join-Path $buildDir "ps2EntryRunner.exe") $relDir
foreach ($dll in $runtimeDlls) {
    $srcDll = Join-Path $buildDir $dll
    if (-not (Test-Path $srcDll)) { throw "Missing required runtime DLL: $srcDll" }
    Copy-Item $srcDll $relDir
}
Copy-Item (Join-Path $root "pmw2_config.ini") $relDir
Copy-Item (Join-Path $root "README_GITHUB.md") (Join-Path $relDir "README.md")
Copy-Item (Join-Path $root "MODDING_GUIDE.md") $relDir
Copy-Item (Join-Path $repoDir "LICENSE") $relDir
"Place loose modded files in ./mods/unpacked/ or custom .RAR levels in ./mods/LEVELS/. See MODDING_GUIDE.md." | Set-Content (Join-Path $relDir "mods\README.txt") -Encoding UTF8

# Compress into release zip
Compress-Archive -Path $relDir -DestinationPath $zipPath -CompressionLevel Optimal -Force

Write-Host "=== PACKAGING COMPLETE ==="
Write-Host "Git Repo: $repoDir"
Write-Host "Release Dir: $relDir"
Write-Host "Release Zip: $zipPath ($([Math]::Round((Get-Item $zipPath).Length / 1MB, 2)) MB)"
Write-Host "Zip SHA256: $((Get-FileHash $zipPath -Algorithm SHA256).Hash)"
