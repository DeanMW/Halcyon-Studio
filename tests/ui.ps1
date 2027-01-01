# Drive the Studio window through Windows UI Automation. Never confirms a keyboard write.
# With -Keyboard it also reads the attached board, compares a draft and cancels.
# The last step saves one project in the temporary folder, checks it and removes it.
param(
    [string]$Executable = "$PSScriptRoot\..\studio\studio.exe",
    [string]$Screenshots,
    [switch]$Keyboard
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName UIAutomationClient, System.Drawing, System.Windows.Forms
Add-Type @'
using System; using System.Runtime.InteropServices;
public class StudioWindow {
    [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint flags);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out Box r);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
    [DllImport("user32.dll")] static extern bool ScreenToClient(IntPtr h, ref Spot p);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr SendMessage(IntPtr h, uint m, IntPtr w, string l);
    // Standard dialogs are driven by handle because UI Automation may not expose their patterns.
    public static void Click(int h) { PostMessage((IntPtr)h, 0xF5, IntPtr.Zero, IntPtr.Zero); }
    public static void Type(int h, string text) { SendMessage((IntPtr)h, 0xC, IntPtr.Zero, text); }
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
function Drag-Mouse($x1, $y1, $x2, $y2, $steps) {
    $h = $app.MainWindowHandle
    $pointer = [Windows.Forms.Cursor]::Position
    [StudioWindow]::Mouse($h, 0x200, $false, $x1, $y1)
    [StudioWindow]::Mouse($h, 0x201, $true, $x1, $y1)
    foreach ($i in 1..$steps) {
        [StudioWindow]::Mouse($h, 0x200, $true, $x1 + ($x2 - $x1) * $i / $steps, $y1 + ($y2 - $y1) * $i / $steps)
        Start-Sleep -Milliseconds 15
    }
    [StudioWindow]::Mouse($h, 0x202, $false, $x2, $y2)
    # Real movement over the window mixes with the posted drag and spoils it.
    if ([Windows.Forms.Cursor]::Position -ne $pointer) { throw 'The mouse moved during a simulated drag. Leave it still and run this again.' }
}
# Drag a slider from one position to another, 0 to 1 across its width.
function Move-Slider($name, $from, $to) {
    $r = (Wait-Name $name).Current.BoundingRectangle
    $y = $r.Top + $r.Height / 2
    Drag-Mouse ($r.Left + $r.Width * $from) $y ($r.Left + $r.Width * $to) $y 10
}
# Draw from the centre of one named square to the centre of another.
function Draw-Line($from, $to, $steps) {
    $a = (Wait-Name $from).Current.BoundingRectangle
    $b = (Wait-Name $to).Current.BoundingRectangle
    Drag-Mouse ($a.Left + $a.Width / 2) ($a.Top + $a.Height / 2) ($b.Left + $b.Width / 2) ($b.Top + $b.Height / 2) $steps
}
# Find a Windows dialog opened by this Studio process.
function Wait-Dialog($title) {
    $match = [Windows.Automation.AndCondition]::new($condition::new($element::NameProperty, $title), $condition::new($element::ProcessIdProperty, $app.Id), $condition::new($element::ControlTypeProperty, [Windows.Automation.ControlType]::Window))
    $timer = [Diagnostics.Stopwatch]::StartNew()
    while ($timer.ElapsedMilliseconds -lt 8000) {
        $found = $element::RootElement.FindFirst('Children', $match)
        if (!$found) { $found = $script:root.FindFirst('Children', $match) }
        if ($found) { return $found }
        Start-Sleep -Milliseconds 50
    }
    throw "No dialog: $title"
}
function Press-Button($dialog, $name) {
    $match = [Windows.Automation.AndCondition]::new($condition::new($element::NameProperty, $name), $condition::new($element::ClassNameProperty, 'Button'))
    $timer = [Diagnostics.Stopwatch]::StartNew()
    while (!($button = $dialog.FindFirst('Descendants', $match))) {
        if ($timer.ElapsedMilliseconds -gt 5000) {
            $seen = $dialog.FindAll('Descendants', [Windows.Automation.Condition]::TrueCondition) | ForEach-Object { $_.Current.Name }
            throw "No button: $name. Found: $($seen -join ' | ')"
        }
        Start-Sleep -Milliseconds 50
    }
    [StudioWindow]::Click($button.Current.NativeWindowHandle)
}
function Test-Label($name, $text, $size, $space) {
    $font = [Drawing.Font]::new('Segoe UI', $size, [Drawing.FontStyle]::Regular, [Drawing.GraphicsUnit]::Pixel)
    $need = $space + [Windows.Forms.TextRenderer]::MeasureText($text, $font, [Drawing.Size]::Empty, [Windows.Forms.TextFormatFlags]::NoPadding).Width
    $have = (Wait-Name $name).Current.BoundingRectangle.Width
    if ($have -lt $need) { throw "Label cut short: $text has $have and needs $need" }
}
# Every key name in the open picker group must fit its button. Layer buttons show only a number.
function Test-Picker($group) {
    Start-Sleep -Milliseconds 250
    $top = (Wait-Name 'Common').Current.BoundingRectangle.Bottom
    $font = [Drawing.Font]::new('Segoe UI', 13, [Drawing.FontStyle]::Regular, [Drawing.GraphicsUnit]::Pixel)
    $keys = @($root.FindAll('Descendants', $condition::new($element::ControlTypeProperty, [Windows.Automation.ControlType]::Button)) |
        Where-Object { $_.Current.BoundingRectangle.Top -ge $top -and $_.Current.BoundingRectangle.Left -gt ($root.Current.BoundingRectangle.Left + 190) })
    if (!$keys) { throw "No keys in $group" }
    $short = foreach ($key in $keys) {
        $text = $key.Current.Name -replace '^.*, layer ', ''
        $need = [Windows.Forms.TextRenderer]::MeasureText($text, $font, [Drawing.Size]::Empty, [Windows.Forms.TextFormatFlags]::NoPadding).Width + 8
        if ($key.Current.BoundingRectangle.Width -lt $need) { "$text ($([int]$key.Current.BoundingRectangle.Width) of $need)" }
    }
    if ($short) { "CUT SHORT in ${group}: $($short -join ', ')"; $script:cut = $true }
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
    Invoke-Name 'Keys Green'; Assert-Name 'Lighting changed'; Assert-Name 'Unsaved changes'
    Invoke-Name 'Undo'; Assert-Name 'Undo applied'
    if (Find-Name 'Unsaved changes') { throw 'Undo left the lighting marked as unsaved' }
    Invoke-Name 'Select all'; Assert-Name 'All keys'
    Invoke-Name 'Keys Red'; Invoke-Name 'Keys colour'; Invoke-Name 'Backlight Ocean'
    Invoke-Name 'Layer 1'; Assert-Name 'Use base colour'
    Invoke-Name 'Clear selection'; Invoke-Name 'Backlight lighting'; Assert-Name 'Turn this on to choose a colour and brightness.'
    Test-Page 'lighting-edited'
    Invoke-Name 'Base layer'
    Invoke-Name 'Display'; Invoke-Name 'Cream'; Invoke-Name 'Row 1, column 1, Navy'; Assert-Name 'Row 1, column 1, Cream'
    Test-Page 'display'
    Invoke-Name 'Undo'; Assert-Name 'Row 1, column 1, Navy'
    # Two mouse moves cross nine squares, so any gap in the line would show.
    Invoke-Name 'Orange'; Draw-Line 'Row 1, column 1, Navy' 'Row 1, column 9, Navy' 2
    foreach ($i in 1..9) { Assert-Name "Row 1, column $i, Orange" }
    Move-Slider 'Drawing brightness' 0.95 0.5; Draw-Line 'Row 11, column 1, Navy' 'Row 11, column 9, Navy' 4
    Test-Page 'display-drawn'
    Invoke-Name 'Undo'; Assert-Name 'Row 11, column 5, Navy'; Assert-Name 'Row 1, column 5, Orange'
    Invoke-Name 'Show layer 3'; Invoke-Name 'Rotate preview'; Test-Page 'display-landscape'; Invoke-Name 'Device'; Assert-Name 'Refresh devices'
    Test-Page 'device'
    Invoke-Name 'Keys'
    Test-Page 'keys-empty'
    if ($Keyboard) {
        Invoke-Name 'Read keyboard'; Assert-Name 'Keyboard keys loaded. Use Save as to keep a backup.'
        Invoke-Name 'Turn right    Vol +'; Invoke-Name 'Nav'; Invoke-Name 'With Ctrl'; Invoke-Name 'Home'
        Assert-Name 'Encoder Turn right    Ctrl+Home    (LCTL(KC_HOME))'
        Test-Page 'keys-nav'
        # These share one row, so a label that does not fit would be cut to dots.
        # Blood needs about 6 points around tab text and 16 around button text, by this measure.
        foreach ($mod in 'Ctrl', 'Shift', 'Alt', 'Win') { Test-Label "With $mod" $mod 13 15 }
        foreach ($tab in 'Common', 'Letters', 'Numbers', 'Function', 'Nav', 'Numpad', 'Media', 'Layers', 'Mouse', 'Lighting') { Test-Label $tab $tab 12 6 }
        foreach ($group in 'Letters', 'Numbers', 'Function', 'Nav', 'Numpad', 'Layers', 'Mouse', 'Common', 'Media') { Invoke-Name $group; Test-Picker $group; Test-Page "keys-$($group.ToLower())" }
        # This tab shares its name with the Lighting page, so find it by its row.
        $row = (Wait-Name 'Common').Current.BoundingRectangle.Top
        foreach ($tab in $root.FindAll('Descendants', $condition::new($element::NameProperty, 'Lighting'))) {
            $pattern = $null
            if ([Math]::Abs($tab.Current.BoundingRectangle.Top - $row) -lt 4 -and $tab.TryGetCurrentPattern([Windows.Automation.InvokePattern]::Pattern, [ref]$pattern)) { $pattern.Invoke(); break }
        }
        if (!$pattern) { throw 'No Lighting key group' }
        Test-Picker 'Lighting'; Test-Page 'keys-lighting'
        if ($cut) { throw 'Some key names are cut short' }
        Invoke-Name 'Layers'; foreach ($way in 'While held, layer 1', 'On / off, layer 7', 'Next key only, layer 1', 'Switch to, layer 0') { Assert-Name $way }
        Invoke-Name 'Media'
        Invoke-Name 'Save to keyboard'; Assert-Name 'Layer 0    /    Encoder Turn right    /    Vol +  to  Ctrl+Home'; Test-Page 'save-keys'
        Invoke-Name 'Cancel'; Assert-Name 'Key save cancelled'
        Invoke-Name 'Compare with keyboard'; Assert-Name 'Keyboard compared with your draft    /    0 key differences    /    1 encoder difference'
        Test-Page 'compare'
        Invoke-Name 'Back to editing'; Invoke-Name 'Undo binding'; Assert-Name 'Turn right    Vol +'; Invoke-Name 'Show layer 1'; Test-Page 'keys-layer-1'
        Invoke-Name 'Display'; Invoke-Name 'Save to keyboard'; Assert-Name 'Save drawing'; Test-Page 'save-drawing'
        Invoke-Name 'Cancel'; Assert-Name 'Drawing not saved to the keyboard'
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
    # Closing must ask first, keep the draft on Cancel, and save a complete project.
    Invoke-Name 'Keys Red'; Assert-Name 'Lighting, Drawing'
    [void]$app.CloseMainWindow()
    Press-Button (Wait-Dialog 'Unsaved changes') 'Cancel'
    Assert-Name 'Lighting, Drawing'; Test-Page 'unsaved'
    # Opening asks too. Pressing the button would block until the dialog closes, so click it with the mouse.
    $r = (Wait-Name 'Open...').Current.BoundingRectangle
    Drag-Mouse ($r.Left + 20) ($r.Top + 10) ($r.Left + 20) ($r.Top + 10) 1
    Press-Button (Wait-Dialog 'Unsaved changes') 'Cancel'; Assert-Name 'Lighting, Drawing'
    Drag-Mouse ($r.Left + 20) ($r.Top + 10) ($r.Left + 20) ($r.Top + 10) 1
    Press-Button (Wait-Dialog 'Unsaved changes') "Don't save"
    Press-Button (Wait-Dialog 'Open layout or profile') 'Cancel'; Assert-Name 'Lighting, Drawing'
    $saved = Join-Path ([IO.Path]::GetTempPath()) "studio-close-$([guid]::NewGuid()).halcyon"
    [void]$app.CloseMainWindow()
    Press-Button (Wait-Dialog 'Unsaved changes') 'Save...'
    $files = Wait-Dialog 'Save Studio profile as'
    $match = [Windows.Automation.AndCondition]::new($condition::new($element::AutomationIdProperty, '1001'), $condition::new($element::ClassNameProperty, 'Edit'))
    $timer = [Diagnostics.Stopwatch]::StartNew()
    while (!($box = $files.FindFirst('Descendants', $match))) {
        if ($timer.ElapsedMilliseconds -gt 5000) { throw 'No file name box' }
        Start-Sleep -Milliseconds 50
    }
    [StudioWindow]::Type($box.Current.NativeWindowHandle, $saved)
    Press-Button $files 'Save'
    if (!$app.WaitForExit(8000)) { throw 'Studio stayed open after saving' }
    $project = Get-Content -LiteralPath $saved -Raw | ConvertFrom-Json
    Remove-Item -LiteralPath $saved
    if ($project.version -ne 5 -or $project.artwork.Count -ne 99 -or $project.project.base.Count -ne 58) { throw 'The project saved on closing is incomplete' }
    Write-Output "PASS window pages$(if ($Keyboard) { ' and read-only keyboard flows' })"
} finally {
    # After a failure the unsaved draft would hold the window open, so end this test's own process.
    if (!$app.HasExited) { $app.Kill(); [void]$app.WaitForExit(3000) }
}
