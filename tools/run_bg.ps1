param([string[]]$Extra = @(), [string]$Preset = "sptr-relwithdebinfo", [int]$Wait = 40, [string]$Shot = "")
# Dev helper for this shared PC: starts the dev build windowed without taking focus,
# waits, and optionally captures its window (PrintWindow, no focus change).
# Claim a game slot first (F:\KK-native-renderer\codex\game-slot.ps1) and stop only this PID.
$pidFile = "$env:TEMP\sptr_pid.txt"
if (Test-Path $pidFile) { Stop-Process -Id ([int](Get-Content $pidFile)) -Force -ErrorAction SilentlyContinue; Start-Sleep 1 }
$d = Join-Path $PSScriptRoot "..\sptr\out\build\$Preset" | Resolve-Path
Remove-Item "$d\run.log" -ErrorAction SilentlyContinue
$env:SDL_WINDOW_ACTIVATE_WHEN_SHOWN = '0'; $env:SDL_WINDOW_ACTIVATE_WHEN_RAISED = '0'
$game = Resolve-Path (Join-Path $PSScriptRoot '..\game')
$args = @("--game_data_root=`"$game`"", '--log_file=run.log', '--fullscreen=false') + $Extra
$p = Start-Process -FilePath "$d\south_park_tr.exe" -ArgumentList $args -WorkingDirectory $d -PassThru
$p.Id | Set-Content $pidFile
Start-Sleep $Wait
if ($Shot) { & "$PSScriptRoot\capture_window.ps1" -ProcessId $p.Id -OutFile (Join-Path $PSScriptRoot "..\shots\$Shot.png") }
"alive=$(-not $p.HasExited)"
