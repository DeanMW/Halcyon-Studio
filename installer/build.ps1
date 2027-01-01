# Build the installable Windows package in dist. Never touches the keyboard or the development build.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$env:PATH = "$root\.tools\bin;$root\.tools\llvm\bin;$env:PATH"
$manifest = [IO.File]::ReadAllText("$root\studio\package.blood")
if ($manifest -notmatch 'version: "([\d.]+)"') { throw 'No version in package.blood' }
$version = $Matches[1]
$runtime = Get-ChildItem "${env:ProgramFiles(x86)}\Microsoft Visual Studio\*\*\VC\Redist\MSVC\*\x64\*.CRT\vcruntime140.dll", "$env:ProgramFiles\Microsoft Visual Studio\*\*\VC\Redist\MSVC\*\x64\*.CRT\vcruntime140.dll" -ErrorAction SilentlyContinue |
    Sort-Object { $_.VersionInfo.FileVersionRaw } | Select-Object -Last 1
if (-not $runtime) { throw 'Visual C++ redistributable files were not found' }

# The development build keeps a console for its command line checks. The packaged one must not open one.
$work = Join-Path ([IO.Path]::GetTempPath()) "halcyon-package-$([guid]::NewGuid())"
$source = New-Item -ItemType Directory "$work\studio"
Copy-Item "$root\studio\*.blood", "$root\studio\*.c", "$root\studio\package.lock" $source
$windowed = $manifest.Replace('"user32"] }', '"user32"], ld_flags: ["-Wl,/SUBSYSTEM:WINDOWS"] }')
if ($windowed -eq $manifest) { throw 'Could not select the windowed build' }
[IO.File]::WriteAllText("$source\package.blood", $windowed)
Push-Location $source
try { & blood build; if ($LASTEXITCODE) { throw 'Build failed' } } finally { Pop-Location }

Add-Type @'
using System; using System.ComponentModel; using System.IO; using System.Runtime.InteropServices;
public static class IconResource {
    [DllImport("kernel32", CharSet = CharSet.Unicode, SetLastError = true)] static extern IntPtr BeginUpdateResource(string file, bool clear);
    [DllImport("kernel32", SetLastError = true)] static extern bool UpdateResource(IntPtr h, IntPtr type, IntPtr name, ushort language, byte[] data, int size);
    [DllImport("kernel32", SetLastError = true)] static extern bool EndUpdateResource(IntPtr h, bool discard);
    static void Check(bool ok) { if (!ok) throw new Win32Exception(); }
    public static void Add(string file, string icon) {
        byte[] ico = File.ReadAllBytes(icon);
        int count = BitConverter.ToUInt16(ico, 4);
        byte[] group = new byte[6 + 14 * count];
        Array.Copy(ico, group, 6);
        IntPtr h = BeginUpdateResource(file, false);
        Check(h != IntPtr.Zero);
        for (int i = 0; i < count; i++) {
            byte[] image = new byte[BitConverter.ToInt32(ico, 6 + 16 * i + 8)];
            Array.Copy(ico, BitConverter.ToInt32(ico, 6 + 16 * i + 12), image, 0, image.Length);
            Array.Copy(ico, 6 + 16 * i, group, 6 + 14 * i, 12);
            group[6 + 14 * i + 12] = (byte)(i + 1);
            Check(UpdateResource(h, (IntPtr)3, (IntPtr)(i + 1), 1033, image, image.Length));
        }
        Check(UpdateResource(h, (IntPtr)14, (IntPtr)1, 1033, group, group.Length));
        Check(EndUpdateResource(h, false));
    }
}
'@
[IconResource]::Add("$source\studio.exe", "$PSScriptRoot\studio.ico")
$bytes = [IO.File]::ReadAllBytes("$source\studio.exe")
if ([BitConverter]::ToUInt16($bytes, [BitConverter]::ToInt32($bytes, 60) + 92) -ne 2) { throw 'The build would open a console window' }

$name = "Halcyon-Studio-$version"
$package = New-Item -ItemType Directory "$work\$name"
Copy-Item "$source\studio.exe" "$package\Halcyon Studio.exe"
Copy-Item $runtime.FullName $package
Copy-Item "$PSScriptRoot\Install.cmd", "$PSScriptRoot\install.ps1", "$PSScriptRoot\uninstall.ps1", "$PSScriptRoot\Read me.txt" $package
foreach ($file in 'LICENSE', 'THIRD-PARTY-NOTICES.md', 'UNICODE-LICENSE.txt') { Copy-Item "$root\.tools\$file" "$package\Blood $file" }
[IO.File]::WriteAllText("$package\version.txt", $version)
$null = New-Item -ItemType Directory -Force "$root\dist"
Compress-Archive $package "$root\dist\$name.zip" -Force
Remove-Item -Recurse -Force $work
"dist\$name.zip  $((Get-FileHash "$root\dist\$name.zip").Hash)"
