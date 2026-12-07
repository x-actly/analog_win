# SPDX-License-Identifier: GPL-2.0-only
# Fetches pinned third-party sources (DSP/SDR core + Dear ImGui) and applies
# the Windows/MSVC + SSE2 patch cleanly. Safe to run repeatedly.
$ErrorActionPreference = "Stop"

$RepoRoot   = Split-Path -Parent $PSScriptRoot
$ThirdParty = Join-Path $RepoRoot "third_party"
$CoreDir    = Join-Path $ThirdParty "fpvdroid"
$ImGuiDir   = Join-Path $ThirdParty "imgui"
$MsvcPatch  = Join-Path $RepoRoot "patches\fpvdroid_msvc_win.patch"

$CoreCommit  = "f80fec206134d1ca30526710c40a67b1b9ca6954"
$ImGuiCommit = "9b0df6c9b64b125db21dc9276cb502eae8fd7302"

New-Item -ItemType Directory -Force -Path $ThirdParty | Out-Null

if (-not (Test-Path (Join-Path $CoreDir "native\dsp\video.cpp"))) {
  Write-Host "Cloning SDR/DSP core into $CoreDir ..."
  if (Test-Path $CoreDir) { Remove-Item -Recurse -Force $CoreDir }
  git clone --no-checkout https://github.com/Auburn/fpvDROID.git $CoreDir
  if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
  git -C $CoreDir checkout $CoreCommit
  if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

  # Initialize only the required submodules (avoid devourer/reference/* Windows MAX_PATH issues)
  git -C $CoreDir submodule update --init third_party/libusb third_party/wifi-sdr
  if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
  git -C (Join-Path $CoreDir "third_party\wifi-sdr") submodule update --init external/devourer
  if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

# Apply Windows/MSVC + SSE2 patch idempotently
git -C $CoreDir apply --reverse --check $MsvcPatch 2>$null
if ($LASTEXITCODE -ne 0) {
  Write-Host "Applying Windows/MSVC + SSE2 patch ..."
  git -C $CoreDir apply --check $MsvcPatch
  if ($LASTEXITCODE -ne 0) { throw "Failed to check patch $MsvcPatch" }
  git -C $CoreDir apply $MsvcPatch
  if ($LASTEXITCODE -ne 0) { throw "Failed to apply patch $MsvcPatch" }
} else {
  Write-Host "Windows/MSVC + SSE2 patch already applied."
}

if (-not (Test-Path (Join-Path $ImGuiDir "imgui.cpp"))) {
  Write-Host "Cloning Dear ImGui into $ImGuiDir ..."
  if (Test-Path $ImGuiDir) { Remove-Item -Recurse -Force $ImGuiDir }
  git clone --no-checkout https://github.com/ocornut/imgui.git $ImGuiDir
  if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
  git -C $ImGuiDir checkout $ImGuiCommit
  if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

Write-Host "All third-party dependencies are ready."
