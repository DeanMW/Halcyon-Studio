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
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
    [DllImport("user32.dll")] static extern bool ScreenToClient(IntPtr h, ref Spot p);
    struct Spot { public int X, Y; }
    // Post to the window directly so the real cursor stays where it is.
    public static void Mouse(IntPtr h, uint message, bool down, double x, double y) {
        var p = new Spot { X = (int)x, Y = (int)y };
        ScreenToClient(h, ref p);
        PostMessage(h, message, (IntPtr)(down ? 1 : 0), (IntPtr)((p.Y << 16) | (p.X & 0xffff)));
    }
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
# Switches and text can share a name with a button, so press the first one that can be pressed.
function Invoke-Name($name) {
    [void](Wait-Name $name)
    foreach ($found in $script:root.FindAll('Descendants', $condition::new($element::NameProperty, $name))) {
        $pattern = $null
        if ($found.TryGetCurrentPattern([Windows.Automation.InvokePattern]::Pattern, [ref]$pattern)) { $pattern.Invoke(); return }
        if ($found.TryGetCurrentPattern([Windows.Automation.TogglePattern]::Pattern, [ref]$pattern)) { $pattern.Toggle(); return }
    }
    throw "Cannot press: $name"
}
function Assert-Name($name) { [void](Wait-Name $name) }
# Drag a slider from one position to another, 0 to 1 across its width.
function Move-Slider($name, $from, $to) {
    $r = (Wait-Name $name).Current.BoundingRectangle
    $y = $r.Top + $r.Height / 2
    [StudioWindow]::Mouse($app.MainWindowHandle, 0x200, $false, $r.Left + $r.Width * $from, $y)
    [StudioWindow]::Mouse($app.MainWindowHandle, 0x201, $true, $r.Left + $r.Width * $from, $y)
    foreach ($i in 1..10) {
        [StudioWindow]::Mouse($app.MainWindowHandle, 0x200, $true, $r.Left + $r.Width * ($from + ($to - $from) * $i / 10), $y)
        Start-Sleep -Milliseconds 15
    }
    [StudioWindow]::Mouse($app.MainWindowHandle, 0x202, $false, $r.Left + $r.Width * $to, $y)
}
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
    Assert-Name 'All keys'
    Test-Page 'lighting'
    Move-Slider 'Keys brightness' 0.95 0.5; Assert-Name '50%'
    Invoke-Name 'Undo'; Assert-Name 'Undo applied'
    if (Find-Name '50%') { throw 'A slider drag took more than one undo' }
    Invoke-Name 'Esc'; Assert-Name '1 key selected'
    Invoke-Name 'Keys Green'; Assert-Name 'Unsaved changes'
    Invoke-Name 'Undo'; Assert-Name 'Undo applied'
    Invoke-Name 'Select all'; Assert-Name 'All keys'
    Invoke-Name 'Keys Red'; Invoke-Name 'Keys colour'; Invoke-Name 'Backlight Ocean'
    Invoke-Name 'Layer 1'; Assert-Name 'Use base colour'
    Invoke-Name 'Clear selection'; Invoke-Name 'Backlight lighting'; Assert-Name 'Turn this on to choose a colour and brightness.'
    Test-Page 'lighting-edited'
    Invoke-Name 'Base layer'
    Invoke-Name 'Display'; Invoke-Name 'Cream'; Invoke-Name 'Row 1, column 1, Navy'; Assert-Name 'Row 1, column 1, Cream'
    Test-Page 'display'
    Invoke-Name 'Undo'; Assert-Name 'Row 1, column 1, Navy'
    Invoke-Name 'Show layer 3'; Invoke-Name 'Rotate preview'; Test-Page 'display-landscape'; Invoke-Name 'Device'; Assert-Name 'Refresh devices'
    Test-Page 'device'
    Invoke-Name 'Keys'
    Test-Page 'keys-empty'
    if ($Keyboard) {
        Invoke-Name 'Read keyboard'; Assert-Name 'Keyboard keys loaded. Use Save as to keep a backup.'
        Invoke-Name 'Turn right    Vol +'; Invoke-Name 'Navigation'; Invoke-Name 'With Ctrl'; Invoke-Name 'Home'
        Assert-Name 'Encoder Turn right    Ctrl+Home    (LCTL(KC_HOME))'
        foreach ($group in 'Letters', 'Numbers', 'Function', 'Numpad', 'Layers', 'Mouse', 'Common', 'Media') { Invoke-Name $group; Test-Page "keys-$($group.ToLower())" }
        Invoke-Name 'Save to keyboard'; Assert-Name 'Layer 0    /    Encoder Turn right    /    Vol +  to  Ctrl+Home'; Test-Page 'save-keys'
        Invoke-Name 'Cancel'; Assert-Name 'Key save cancelled'
        Invoke-Name 'Compare with keyboard'; Assert-Name 'Keyboard compared with your draft    /    0 key differences    /    1 encoder difference'
        Test-Page 'compare'
        Invoke-Name 'Back to editing'; Invoke-Name 'Undo binding'; Assert-Name 'Turn right    Vol +'; Invoke-Name 'Show layer 1'; Test-Page 'keys-layer-1'
        Invoke-Name 'Device'; Invoke-Name 'Test keys'; Assert-Name 'Unlock and test'; Test-Page 'key-test'
        Invoke-Name 'Cancel'; Assert-Name 'Key test cancelled'
    }
    Invoke-Name 'Lighting'; Assert-Name 'All keys'
    if ($Keyboard) {
        # Full-colour firmware asks to confirm. Older firmware must refuse a custom colour.
        Invoke-Name 'Keys Green'; Invoke-Name 'Save to keyboard'
        $refused = 'Nothing saved. Custom colours need a keyboard firmware update. Live preview works now.'
        $timer = [Diagnostics.Stopwatch]::StartNew()
        while (!(Find-Name $refused) -and !(Find-Name 'Save lighting')) {
            if ($timer.Elapsed.TotalSeconds -gt 8) { throw 'No answer to a custom colour save' }
            Start-Sleep -Milliseconds 50
        }
        if (Find-Name 'Save lighting') { Invoke-Name 'Cancel'; Assert-Name 'Lighting save cancelled'; $answer = 'offered' } else { Invoke-Name 'OK'; Assert-Name 'Live preview'; $answer = 'refused by this firmware' }
        Write-Output "Custom colour save $answer. Nothing was written."
    }
    Write-Output "PASS window pages$(if ($Keyboard) { ' and read-only keyboard flows' })"
} finally {
    if (!$app.HasExited) { [void]$app.CloseMainWindow(); [void]$app.WaitForExit(3000) }
}
