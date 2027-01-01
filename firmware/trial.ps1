# SPDX-License-Identifier: GPL-3.0-or-later
# Read-only checks for the saved Lily58 sync-v1 hardware trial.
param(
    [string]$Layout = "$PSScriptRoot\..\vial-layout.vil",
    [switch]$AfterInstall,
    [switch]$RequireProfile,
    [switch]$CheckProfileImages
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$studio = Join-Path $root 'studio\studio.exe'
$images = @{
    'recovery\splitkb_halcyon_lily58_rev2_vial_hlc_display.uf2' = '336005de8bcb8a6ca6328ac29b1a378bf6831da9ae0b37cb147c1ac49e49ff85'
    'recovery\splitkb_halcyon_lily58_rev2_vial_hlc_encoder_rev2.uf2' = 'f78602b1a8e2bafa462af696560c3f3f107281ea3aec2ffe998efc4ac34d5b43'
    'experimental\sync-v1\sync_TFT_DISPLAY.uf2' = '80100cd77d7765ffc98e3ade54126b30fb3c1117e9f749c6ed4f9f24bad9628b'
    'experimental\sync-v1\sync_ENCODER_REV2.uf2' = '50f70918baa4a6c80d219a1f434292e542c1e34a19fd3be248bba61e504cf270'
}
if ($CheckProfileImages -or $RequireProfile) {
    $images['experimental\profile-guarded\profile_TFT_DISPLAY.uf2'] = '431399f5b830e3879cc1fa4cc18c191cf5e060eef4611d4b3c4a460d0542234d'
    $images['experimental\profile-guarded\profile_ENCODER_REV2.uf2'] = '40ae887452b29c15fdfcdd2b19b88bf04afccaeabe086df8130989388dd77f5a'
}
foreach ($name in $images.Keys) {
    $file = Join-Path $root ".tools\$name"
    if ((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $images[$name]) {
        throw "Unexpected firmware image at $file"
    }
}
Write-Output "$($images.Count) saved images match the trial checksums."
$backup = Get-Content -LiteralPath $Layout -Raw -Encoding UTF8 | ConvertFrom-Json
if ($backup.uid -ne 132683540558915348L -or $backup.encoder_layout.Count -ne 8) {
    throw 'Expected a Lily58 backup with eight layers of encoder bindings.'
}
& $studio --check-layout $Layout
if ($LASTEXITCODE) { throw 'Cannot validate layout.' }
$info = & $studio --inspect
Write-Output $info
if ($LASTEXITCODE -or $info -notlike 'Vial 6 | 8 layers | VialRGB 1 | Brightness limit 128 | 68 LEDs reported | *') {
    throw 'Unexpected keyboard configuration.'
}
& $studio --compare-layout $Layout
if ($LASTEXITCODE) { throw 'Check the backup and resolve any main key differences.' }
if ($RequireProfile -and $info -notlike '* | Studio sync v1 on both halves | Onboard profiles v[12] on USB controller') {
    throw 'USB controller does not confirm onboard profile support with a paired peer.'
}
if ($AfterInstall -and $info -notlike '* | Studio sync v1 on both halves*') {
    throw 'Both halves must confirm Studio sync v1 before per-key testing.'
}
Write-Output 'Check encoder actions, advanced settings, display and lighting separately.'
