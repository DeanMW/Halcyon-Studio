# Drive the Studio window through Windows UI Automation. Never confirms a keyboard write.
# With -Keyboard it also reads the attached board, compares a draft and cancels.
param(
    [string]$Executable = "$PSScriptRoot\..\studio\studio.exe",
    [string]$Screenshots,
    [switch]$Keyboard
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName UIAutomationClient, System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices;
public class StudioWindow {
    [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint flags);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out Box r);
    public struct Box { public int L, T, R, B; }
}
'@
$element = [Windows.Automation.AutomationElement]
$condition = [Windows.Automation.PropertyCondition]
function Find-Name($name) { $script:root.FindFirst('Descendants', $condition::new($element::NameProperty, $name)) }
function Wait-Name($name) {
    $timer = [Diagnostics.Stopwatch]::StartNew()
    while ($timer.ElapsedMilliseconds -lt 5000) {
        $found = Find-Name $name
        if ($found) { return $found }
        Start-Sleep -Milliseconds 30
    }
    throw "Missing: $name"
}
function Invoke-Name($name) { (Wait-Name $name).GetCurrentPattern([Windows.Automation.InvokePattern]::Pattern).Invoke() }
function Assert-Name($name) { [void](Wait-Name $name) }
# Every button must fit inside the window.
function Test-Page($label) {
    Start-Sleep -Milliseconds 250
    $window = $root.Current.BoundingRectangle
    foreach ($b in $root.FindAll('Descendants', $condition::new($element::ControlTypeProperty, [Windows.Automation.ControlType]::Button))) {
        $r = $b.Current.BoundingRectangle
        if ($r.Right -gt $window.Right -or $r.Bottom -gt $window.Bottom) { throw "Cut off on ${label}: $($b.Current.Name)" }
    }
    if (!$Screenshots) { return }
    $box = New-Object StudioWindow+Box
    [void][StudioWindow]::GetWindowRect($app.MainWindowHandle, [ref]$box)
    $image = New-Object Drawing.Bitmap ($box.R - $box.L), ($box.B - $box.T)
    $canvas = [Drawing.Graphics]::FromImage($image)
    $dc = $canvas.GetHdc()
    [void][StudioWindow]::PrintWindow($app.MainWindowHandle, $dc, 2)
    $canvas.ReleaseHdc($dc)
    $image.Save((Join-Path $Screenshots "$label.png"))
    $canvas.Dispose(); $image.Dispose()
}
$app = Start-Process -FilePath $Executable -PassThru
try {
    $timer = [Diagnostics.Stopwatch]::StartNew()
    while ($app.MainWindowHandle -eq [IntPtr]::Zero) {
        if ($app.HasExited -or $timer.Elapsed.TotalSeconds -gt 15) { throw 'Studio startup failed' }
        Start-Sleep -Milliseconds 50
        $app.Refresh()
    }
    $root = $element::FromHandle($app.MainWindowHandle)
    $hint = 'selected    /    Click keys to toggle, then choose a colour.'
    Assert-Name "0 $hint"
    Invoke-Name 'Select all'; Assert-Name "58 $hint"
    Invoke-Name 'Iris'; Invoke-Name 'Undo'; Assert-Name 'Undo applied'
    Invoke-Name 'Base layer'; Assert-Name 'Use base colour'
    Test-Page 'lighting'
    Invoke-Name 'Layer 1'; Invoke-Name 'Clear selection'; Assert-Name "0 $hint"
    Invoke-Name 'Display'; Invoke-Name 'Cream'; Invoke-Name 'Row 1, column 1, Navy'; Assert-Name 'Row 1, column 1, Cream'
    Test-Page 'display'
    Invoke-Name 'Undo'; Assert-Name 'Row 1, column 1, Navy'
    Invoke-Name 'Device'; Assert-Name 'Refresh devices'
    Test-Page 'device'
    Invoke-Name 'Keys'
    Test-Page 'keys-empty'
    if ($Keyboard) {
        Invoke-Name 'Read keyboard'; Assert-Name 'Keyboard keys loaded. Use Save as to keep a backup.'
        Invoke-Name 'Turn right    Vol +'; Invoke-Name 'Navigation'; Invoke-Name 'With Ctrl'; Invoke-Name 'Home'
        Assert-Name 'Encoder Turn right    Ctrl+Home    (LCTL(KC_HOME))'
        foreach ($group in 'Letters', 'Numbers', 'Function', 'Numpad', 'Layers', 'Mouse', 'Common', 'Media') { Invoke-Name $group; Test-Page "keys-$($group.ToLower())" }
        Invoke-Name 'Save to keyboard'; Assert-Name 'Layer 0    /    Encoder Turn right    /    Vol +  to  Ctrl+Home'
        Invoke-Name 'Cancel'; Assert-Name 'Key save cancelled'
        Invoke-Name 'Compare with keyboard'; Assert-Name 'Keyboard compared with your draft    /    0 key differences    /    1 encoder difference'
        Test-Page 'compare'
        Invoke-Name 'Back to editing'; Invoke-Name 'Undo binding'; Assert-Name 'Turn right    Vol +'
        Invoke-Name 'Device'; Invoke-Name 'Test keys'; Assert-Name 'Unlock and test'
        Invoke-Name 'Cancel'; Assert-Name 'Key test cancelled'
    }
    Invoke-Name 'Lighting'; Assert-Name "0 $hint"
    Write-Output "PASS window pages$(if ($Keyboard) { ' and read-only keyboard flows' })"
} finally {
    if (!$app.HasExited) { [void]$app.CloseMainWindow(); [void]$app.WaitForExit(3000) }
}
