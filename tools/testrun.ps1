<#
  Runs the development build once for a test, the way the playbook asks
  (chapter 6): one game test at a time on the PC (the machine wide slot
  Global\south-park-tr-game-test-slot), muted, windowed, without taking the
  focus, with a private data folder (never the player's), and stopped after
  -Seconds. The log is left in work\runs\<Name>\logs.

  .\tools\testrun.ps1 -Name boot -Seconds 30 [-DevInput "10:start;13:a"] [-Extra @("--log.level=debug")]
#>
param(
    [Parameter(Mandatory = $true)][string]$Name,
    [int]$Seconds = 30,
    [string]$DevInput = "",
    [string[]]$Extra = @(),
    [string]$GameDir = "",
    [string]$Exe = "",
    [string]$Snaps = ""        # "12;20.5": pictures of the game window (snap_window.ps1) at those seconds
)
$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$work = Join-Path (Split-Path -Parent $repo) "work"
if (-not $Exe) { $Exe = "$repo\sptr\out\build\sptr-relwithdebinfo\south_park_tr_game.exe" }
if (-not $GameDir) { $GameDir = "$repo\game" }
$run = Join-Path $work "runs\$Name"
$env:TEMP = Join-Path $work "tmp"; $env:TMP = $env:TEMP   # Add-Type's temporary files stay in the work folder

$slot = New-Object System.Threading.Mutex($false, "Global\south-park-tr-game-test-slot")
if (-not $slot.WaitOne([TimeSpan]::FromSeconds(30))) { "The game test slot is held by another run: nothing started."; exit 9 }
try {
    New-Item -ItemType Directory -Force $run | Out-Null
    Get-ChildItem $run -Filter *.log -Recurse -ErrorAction SilentlyContinue | ForEach-Object { $_.Delete() }
    $env:SPTR_DEV_INPUT = $DevInput
    $env:SDL_WINDOW_ACTIVATE_WHEN_SHOWN = "0"   # do not take the focus from the person using the PC
    $args = @("--app.root=`"$run`"", "--game_data_root=`"$GameDir`"", "--ui.fullscreen=false", "--apu.mute=true",
              "--ui.window_width=960", "--ui.window_height=540") + $Extra
    $p = Start-Process -FilePath $Exe -WorkingDirectory (Split-Path -Parent $Exe) -ArgumentList $args -PassThru
    $start = Get-Date
    $times = @($Snaps -split ';' | Where-Object { $_ } | ForEach-Object { [double]$_ } | Sort-Object)
    if ($times.Count) { New-Item -ItemType Directory -Force "$run\snaps" | Out-Null; Get-ChildItem "$run\snaps" | ForEach-Object { $_.Delete() } }
    foreach ($t in $times) {
        $wait = $t - ((Get-Date) - $start).TotalSeconds
        if ($wait -gt 0 -and -not $p.WaitForExit([int]($wait * 1000))) {
            try { & "$PSScriptRoot\snap_window.ps1" -ProcessId $p.Id -OutFile "$run\snaps\$t.png" | Out-Null } catch { "snap at $t failed: $_" }
        }
    }
    $left = $Seconds - ((Get-Date) - $start).TotalSeconds
    $exited = $p.HasExited -or $p.WaitForExit([int][Math]::Max(0, $left * 1000))
    if (-not $exited) {
        # Close the window as a player would (WM_CLOSE), so the game shuts down and writes its shader manifest;
        # killed only if it has not gone within 20 s.
        Add-Type -Namespace SptrTest -Name Win -MemberDefinition @'
public delegate bool EnumProc(System.IntPtr h, System.IntPtr l);
[System.Runtime.InteropServices.DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc f, System.IntPtr l);
[System.Runtime.InteropServices.DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(System.IntPtr h, out uint pid);
[System.Runtime.InteropServices.DllImport("user32.dll")] public static extern bool IsWindowVisible(System.IntPtr h);
[System.Runtime.InteropServices.DllImport("user32.dll")] public static extern bool PostMessageW(System.IntPtr h, uint m, System.IntPtr w, System.IntPtr l);
public static void CloseAll(uint want) {
    EnumWindows((h, l) => { uint pid; GetWindowThreadProcessId(h, out pid);
        if (pid == want && IsWindowVisible(h)) PostMessageW(h, 0x10, System.IntPtr.Zero, System.IntPtr.Zero);
        return true; }, System.IntPtr.Zero);
}
'@ -ErrorAction SilentlyContinue
        [SptrTest.Win]::CloseAll([uint32]$p.Id)
        if ($p.WaitForExit(20000)) { $closed = $true } else { $p.Kill(); $p.WaitForExit(); $closed = $false }
    }
    "exited by itself: $exited, closed: $(if ($exited) { '-' } else { $closed }), exit code: $(if ($exited -or $closed) { $p.ExitCode } else { 'killed' })"
    "log: $run\logs"
} finally {
    $env:SPTR_DEV_INPUT = ""
    $slot.ReleaseMutex()
    $slot.Dispose()
}
