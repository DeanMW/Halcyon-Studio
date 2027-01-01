# Build the single-file Windows setup in dist. Never touches the keyboard or the development build.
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

# Gather the files setup carries, then build it with the C runtime included so it runs anywhere.
$parts = New-Item -ItemType Directory "$work\parts"
Copy-Item "$source\studio.exe" "$parts\Halcyon Studio.exe"
Copy-Item $runtime.FullName "$parts\vcruntime140.dll"
Copy-Item "$PSScriptRoot\uninstall.ps1", "$PSScriptRoot\studio.ico", "$PSScriptRoot\setup.manifest", "$PSScriptRoot\setup.rc", "$PSScriptRoot\setup.c" $parts
Copy-Item "$root\LICENSE" "$parts\Studio LICENSE"
foreach ($file in 'LICENSE', 'THIRD-PARTY-NOTICES.md', 'UNICODE-LICENSE.txt') { Copy-Item "$root\.tools\$file" "$parts\Blood $file" }
[IO.File]::WriteAllText("$parts\version.txt", $version)
$kit = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\*\x64\rc.exe" | Select-Object -Last 1
if (-not $kit) { throw 'The Windows SDK resource compiler was not found' }
$include = Join-Path "${env:ProgramFiles(x86)}\Windows Kits\10\Include" $kit.Directory.Parent.Name
Push-Location $parts
try {
    & $kit.FullName /nologo /I "$include\um" /I "$include\shared" "/dVERSION_TEXT=$version" "/dVERSION_COMMAS=$($version.Replace('.', ',')),0" /fo setup.res setup.rc
    if ($LASTEXITCODE) { throw 'Setup resources failed' }
    & clang -O2 -Wall -Wextra -Werror -fms-runtime-lib=static -fuse-ld=lld "-DVERSION=\`"$version\`"" setup.c setup.res -o setup.exe -luser32 -lshell32 -lole32 -luuid -ladvapi32 '-Wl,/SUBSYSTEM:WINDOWS,/MANIFEST:NO'
    if ($LASTEXITCODE) { throw 'Setup failed to build' }
} finally { Pop-Location }
$null = New-Item -ItemType Directory -Force "$root\dist"
$out = "Halcyon-Studio-Setup-$version.exe"
Copy-Item "$parts\setup.exe" "$root\dist\$out" -Force
Remove-Item -Recurse -Force $work
"dist\$out  $((Get-FileHash "$root\dist\$out").Hash)"
