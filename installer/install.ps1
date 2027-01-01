# Install or update Halcyon Studio for the current user. Needs no administrator rights.
param([string]$Name = 'Halcyon Studio')
$ErrorActionPreference = 'Stop'
$target = Join-Path $env:LOCALAPPDATA "Programs\$Name"
$exe = Join-Path $target 'Halcyon Studio.exe'
if (Get-Process 'Halcyon Studio' -ErrorAction SilentlyContinue | Where-Object Path -eq $exe) {
    Write-Host 'Halcyon Studio is open. Save your work, close it and run Install again.'
    exit 1
}
# Studio is not code signed, and Smart App Control blocks unsigned apps it does not know.
$control = Get-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Control\CI\Policy' -ErrorAction SilentlyContinue
if ($control.VerifiedAndReputablePolicyState -eq 1) {
    Write-Host 'Smart App Control is on, so Windows would block Halcyon Studio because it is not code signed. Nothing was installed.'
    exit 1
}
$version = [IO.File]::ReadAllText("$PSScriptRoot\version.txt")
$files = 'Halcyon Studio.exe', 'vcruntime140.dll', 'uninstall.ps1', 'version.txt', 'Read me.txt', 'Blood LICENSE', 'Blood THIRD-PARTY-NOTICES.md', 'Blood UNICODE-LICENSE.txt'
$null = New-Item -ItemType Directory -Force $target
# Copy everything before replacing anything, so a failed copy leaves the old version working.
foreach ($file in $files) { Copy-Item "$PSScriptRoot\$file" "$target\$file.new" -Force }
foreach ($file in $files) { Move-Item "$target\$file.new" "$target\$file" -Force }

$shortcut = (New-Object -ComObject WScript.Shell).CreateShortcut((Join-Path ([Environment]::GetFolderPath('Programs')) "$Name.lnk"))
$shortcut.TargetPath = $exe
$shortcut.WorkingDirectory = [Environment]::GetFolderPath('MyDocuments')
$shortcut.Save()

$key = "HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\$Name"
$null = New-Item $key -Force
$remove = "powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File `"$target\uninstall.ps1`""
foreach ($entry in @{ DisplayName = $Name; DisplayVersion = $version; DisplayIcon = $exe; InstallLocation = $target; UninstallString = $remove; QuietUninstallString = "$remove -Quiet" }.GetEnumerator()) {
    Set-ItemProperty $key $entry.Key $entry.Value
}
foreach ($flag in 'NoModify', 'NoRepair') { Set-ItemProperty $key $flag 1 -Type DWord }
Set-ItemProperty $key EstimatedSize ([int]((Get-ChildItem $target -File | Measure-Object Length -Sum).Sum / 1KB)) -Type DWord
Write-Host "Halcyon Studio $version is installed. Open it from the Start menu."
