param([string[]]$Extra = @(), [int]$BootWait = 35, [string]$Preset = "sptr-relwithdebinfo")
# Dev helper: (re)starts the dev build with a fresh run.log and waits for the title screen.
Get-Process south_park_tr -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 500
$d = Join-Path $PSScriptRoot "..\sptr\out\build\$Preset" | Resolve-Path
Remove-Item "$d\run.log" -ErrorAction SilentlyContinue
$args = @("--game_data_root=`"$(Resolve-Path (Join-Path $PSScriptRoot '..\game'))`"", '--log_file=run.log', '--license_mask=1') + $Extra
Start-Process -FilePath "$d\south_park_tr.exe" -ArgumentList $args -WorkingDirectory $d | Out-Null
Start-Sleep $BootWait
