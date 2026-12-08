param(
    [string]$Version = "v1.0.1",
    [string]$CommitMessage = "",
    [switch]$SkipTests
)

$ErrorActionPreference = "Stop"
$env:PATH = "E:\DevTools\git\cmd;E:\DevTools\cmake\cmake-4.5.1-windows-x86_64\bin;E:\DevTools\ninja;E:\DevTools\llvm-mingw\llvm-mingw-20261117-ucrt-x86_64\bin;" + $env:PATH

$root = "E:\Games\PS2\PC-Ports\pmw2-pc"
$buildDir = Join-Path $root "PS2Recomp\build"
$runnerDir = Join-Path $buildDir "ps2xRuntime"
$outRoot = Join-Path $root "github_upload"
$repoDir = Join-Path $outRoot "repo"
$relName = "PacManWorld2-PC-Port-$Version-Win64"
$relDir = Join-Path $outRoot $relName
$zipPath = Join-Path $outRoot "$relName.zip"

Write-Host "[1/5] Building ps2EntryRunner + ps2x_tests..." -ForegroundColor Cyan
ninja -C $buildDir ps2EntryRunner ps2x_tests
if ($LASTEXITCODE -ne 0) { throw "Runtime build failed!" }

Write-Host "[2/5] Building PMW2_Launcher.exe..." -ForegroundColor Cyan
& (Join-Path $root "launcher\build_launcher.bat")
if ($LASTEXITCODE -ne 0) { throw "Launcher build failed!" }

if (-not $SkipTests) {
    Write-Host "[3/5] Running ps2x_tests gate..." -ForegroundColor Cyan
    Push-Location (Join-Path $root "PS2Recomp")
    $env:PS2X_GS_THREADS = "1"
    $env:PS2X_FAST_VU = "0"
    & (Join-Path $buildDir "ps2xTest\ps2x_tests.exe") | Select-Object -Last 6
    $rc = $LASTEXITCODE
    Pop-Location
    if ($rc -ne 0) { throw "Unit tests failed (exit $rc)! Aborting release sync." }
}

Write-Host "[4/5] Syncing GitHub repo (preserving git history)..." -ForegroundColor Cyan
if (-not (Test-Path (Join-Path $repoDir ".git"))) {
    throw "Git repo not initialized at $repoDir. Run launcher\package_github_release.ps1 first."
}

Copy-Item (Join-Path $root "README_GITHUB.md") (Join-Path $repoDir "README.md") -Force
Copy-Item (Join-Path $root "MODDING_GUIDE.md") (Join-Path $repoDir "MODDING_GUIDE.md") -Force
Copy-Item (Join-Path $root ".gitignore") (Join-Path $repoDir ".gitignore") -Force
Copy-Item (Join-Path $root "pmw2_config_public.ini") (Join-Path $repoDir "pmw2_config.ini") -Force
Copy-Item (Join-Path $root "pmw2_config.toml") (Join-Path $repoDir "pmw2_config.toml") -Force
Copy-Item (Join-Path $root "recomplauncher.json") (Join-Path $repoDir "recomplauncher.json") -Force
New-Item -ItemType Directory -Path (Join-Path $repoDir "achievements") -Force | Out-Null
Copy-Item (Join-Path $root "achievements\pmw2_achievements.json") (Join-Path $repoDir "achievements\pmw2_achievements.json") -Force

foreach ($lf in @("iso9660.h","pmw2_launcher.cpp","pmw2_launcher.manifest","pmw2_launcher.rc","build_launcher.bat","package_github_release.ps1","sync_and_release.ps1")) {
    Copy-Item (Join-Path $root "launcher\$lf") (Join-Path $repoDir "launcher\$lf") -Force
}

git -C (Join-Path $root "PS2Recomp") diff -- . ":(exclude)ps2xRuntime/src/runner/*" | Set-Content (Join-Path $repoDir "runtime_patches\ps2recomp_pmw2.patch") -Encoding UTF8

$extraFiles = @(
    "ps2xRuntime\include\pmw2_achievements.h",
    "ps2xRuntime\include\pmw2_graphics_config.h",
    "ps2xRuntime\include\pmw2_logger.h",
    "ps2xRuntime\include\pmw2_modding.h",
    "ps2xRuntime\include\pmw2_overlay.h",
    "ps2xRuntime\include\pmw2_perf_tap.h",
    "ps2xRuntime\include\runtime\gs\gs_gl_backend.h",
    "ps2xRuntime\include\runtime\gs\pmw2_hd_textures.h",
    "ps2xRuntime\src\lib\pmw2_achievements.cpp",
    "ps2xRuntime\src\lib\pmw2_overlay.cpp",
    "ps2xRuntime\src\lib\gs\gs_gl_backend.cpp",
    "ps2xRuntime\src\lib\gs\pmw2_hd_textures.cpp",
    "ps2xRuntime\src\lib\vu\ps2_vu1_jit.h"
)
foreach ($ef in $extraFiles) {
    $dst = Join-Path $repoDir "runtime_patches\extra_files\$ef"
    New-Item -ItemType Directory -Path (Split-Path $dst -Parent) -Force | Out-Null
    Copy-Item (Join-Path $root "PS2Recomp\$ef") $dst -Force
}

Push-Location $repoDir
git add -A
$dirty = git status --porcelain
if ($dirty) {
    if (-not $CommitMessage) { $CommitMessage = "Sync runtime & launcher ($Version)" }
    git commit -m $CommitMessage
} else {
    Write-Host "Repo already up to date (no changes to commit)." -ForegroundColor Yellow
}
Pop-Location

Write-Host "[5/5] Building synced Release zip ($relName.zip)..." -ForegroundColor Cyan
if (Test-Path $relDir) { Remove-Item $relDir -Recurse -Force }
if (Test-Path $zipPath) { Remove-Item $zipPath -Force }
New-Item -ItemType Directory -Path $relDir, (Join-Path $relDir "mods") -Force | Out-Null

$runtimeDlls = @(
    "avcodec-61.dll","avutil-59.dll","brotlicommon.dll","brotlidec.dll","brotlienc.dll",
    "jxl.dll","jxl_cms.dll","jxl_threads.dll","libc++.dll","libsharpyuv.dll",
    "libunwind.dll","libwebp.dll","libwebpmux.dll","swresample-5.dll","swscale-8.dll","zlib1.dll"
)
Copy-Item (Join-Path $root "PMW2_Launcher.exe") $relDir
Copy-Item (Join-Path $runnerDir "ps2EntryRunner.exe") $relDir
foreach ($dll in $runtimeDlls) { Copy-Item (Join-Path $runnerDir $dll) $relDir }
Copy-Item (Join-Path $root "pmw2_config_public.ini") (Join-Path $relDir "pmw2_config.ini") -Force
Copy-Item (Join-Path $root "recomplauncher.json") $relDir
New-Item -ItemType Directory -Path (Join-Path $relDir "achievements") -Force | Out-Null
Copy-Item (Join-Path $root "achievements\pmw2_achievements.json") (Join-Path $relDir "achievements\pmw2_achievements.json") -Force
Copy-Item (Join-Path $root "README_GITHUB.md") (Join-Path $relDir "README.md")
Copy-Item (Join-Path $root "MODDING_GUIDE.md") $relDir
Copy-Item (Join-Path $repoDir "LICENSE") $relDir
"Place loose modded files in ./mods/unpacked/ or custom .RAR levels in ./mods/LEVELS/. See MODDING_GUIDE.md." | Set-Content (Join-Path $relDir "mods\README.txt") -Encoding UTF8

Compress-Archive -Path (Join-Path $relDir "*") -DestinationPath $zipPath -CompressionLevel Optimal -Force

Write-Host "`n=== SYNC COMPLETE ($Version) ===" -ForegroundColor Green
Write-Host "ps2EntryRunner.exe SHA256: $((Get-FileHash (Join-Path $runnerDir 'ps2EntryRunner.exe') -Algorithm SHA256).Hash)"
Write-Host "PMW2_Launcher.exe  SHA256: $((Get-FileHash (Join-Path $root 'PMW2_Launcher.exe') -Algorithm SHA256).Hash)"
Write-Host "Release Zip        SHA256: $((Get-FileHash $zipPath -Algorithm SHA256).Hash)"
Write-Host "Next: git -C `"$repoDir`" push origin main  + upload $zipPath to GitHub Releases ($Version)"
