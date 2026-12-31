param(
    [string]$Executable = "$PSScriptRoot\studio.exe",
    [ValidateRange(1,600)][int]$IdleSeconds = 60,
    [ValidateRange(1,10)][int]$Runs = 1,
    [ValidateRange(1,600)][int]$AfterInputSeconds = 2
)
# UI Automation observes the updated selection count, not GPU presentation.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName UIAutomationClient
function Find-StudioText($root, $name) {
    $condition = [System.Windows.Automation.PropertyCondition]::new(
        [System.Windows.Automation.AutomationElement]::NameProperty, $name)
    $root.FindFirst([System.Windows.Automation.TreeScope]::Descendants, $condition)
}
for ($run = 1; $run -le $Runs; $run++) {
    $timer = [Diagnostics.Stopwatch]::StartNew()
    $app = Start-Process -FilePath $Executable -WindowStyle Normal -PassThru
    try {
        do {
            $app.Refresh()
            if ($app.HasExited -or $timer.Elapsed.TotalSeconds -gt 15) { throw 'Studio startup failed' }
            if ($app.MainWindowHandle -ne [IntPtr]::Zero) { break }
            Start-Sleep -Milliseconds 10
        } while ($true)
        $startup = $timer.ElapsedMilliseconds
        Start-Sleep -Seconds 2
        $app.Refresh()
        $cpu = $app.TotalProcessorTime
        $memory = $app.WorkingSet64
        $handles = $app.HandleCount
        Start-Sleep -Seconds $IdleSeconds
        $app.Refresh()
        $idle = ($app.TotalProcessorTime - $cpu).TotalMilliseconds
        $mem = $app.WorkingSet64
        $handleDelta = $app.HandleCount - $handles
        $root = [System.Windows.Automation.AutomationElement]::FromHandle($app.MainWindowHandle)
        $samples = foreach ($i in 1..100) {
            $action = (Find-StudioText $root 'Esc').GetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern)
            $expected = "$($i % 2) selected    /    Click keys to toggle, then choose a colour."
            $timer.Restart()
            $action.Invoke()
            while (!(Find-StudioText $root $expected)) {
                if ($timer.ElapsedMilliseconds -gt 2000) { throw "Selection $i timed out" }
            }
            $timer.Elapsed.TotalMilliseconds
        }
        Start-Sleep -Seconds 1
        $app.Refresh()
        $cpu = $app.TotalProcessorTime
        Start-Sleep -Seconds $AfterInputSeconds
        $app.Refresh()
        [pscustomobject]@{
            Run = $run
            WindowMs = $startup
            SelectionP95Ms = [math]::Round(($samples | Sort-Object)[94], 2)
            WorkingMiB = [math]::Round($mem / 1MB, 2)
            IdleDeltaMiB = [math]::Round(($mem - $memory) / 1MB, 2)
            HandleDelta = $handleDelta
            IdleCpuMs = $idle
            AfterInputSeconds = $AfterInputSeconds
            PostAutomationCpuMs = ($app.TotalProcessorTime - $cpu).TotalMilliseconds
        }
    } finally {
        if (!$app.HasExited) { [void]$app.CloseMainWindow(); [void]$app.WaitForExit(3000) }
    }
}
