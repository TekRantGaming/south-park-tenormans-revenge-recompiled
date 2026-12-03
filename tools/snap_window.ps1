param(
    [Parameter(Mandatory = $true)][int]$ProcessId,
    [Parameter(Mandatory = $true)][string]$OutFile
)
# Captures a process's main window with PrintWindow (PW_RENDERFULLCONTENT), so the
# window is neither brought to the front nor given the focus: whoever is using
# the PC keeps their window. Works for a covered window too.
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class SnapWin {
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
    [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint flags);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr h);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    public delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc f, IntPtr l);
    // The process's largest visible top level window (the game's), or zero. A minimised one (something on the
    // desktop minimised every window) is restored first, without the focus.
    public static IntPtr Find(uint want) {
        IntPtr best = IntPtr.Zero; long area = 0;
        bool restored = false;
        EnumWindows((h, l) => {
            uint pid; GetWindowThreadProcessId(h, out pid);
            if (pid == want && IsWindowVisible(h) && IsIconic(h)) { ShowWindow(h, 4); restored = true; }  // SW_SHOWNOACTIVATE
            return true;
        }, IntPtr.Zero);
        if (restored) System.Threading.Thread.Sleep(700);
        EnumWindows((h, l) => {
            uint pid; GetWindowThreadProcessId(h, out pid);
            if (pid != want || !IsWindowVisible(h)) return true;
            RECT r; GetClientRect(h, out r);
            long a = (long)(r.R - r.L) * (r.B - r.T);
            if (a > area) { area = a; best = h; }
            return true;
        }, IntPtr.Zero);
        return best;
    }
    // What the process has, for the error message.
    public static string Describe(uint want) {
        var sb = new System.Text.StringBuilder();
        EnumWindows((h, l) => {
            uint pid; GetWindowThreadProcessId(h, out pid);
            if (pid != want) return true;
            RECT r; GetClientRect(h, out r);
            sb.AppendFormat("[{0} visible={1} {2}x{3}] ", h, IsWindowVisible(h), r.R - r.L, r.B - r.T);
            return true;
        }, IntPtr.Zero);
        return sb.ToString();
    }
}
'@
[SnapWin]::SetProcessDPIAware() | Out-Null
$p = Get-Process -Id $ProcessId
$h = [SnapWin]::Find([uint32]$ProcessId)
if ($h -eq [IntPtr]::Zero) { throw "Process $ProcessId has no visible window: $([SnapWin]::Describe([uint32]$ProcessId))" }
$r = New-Object SnapWin+RECT
[SnapWin]::GetClientRect($h, [ref]$r) | Out-Null
$w = [Math]::Max(1, $r.R - $r.L); $hgt = [Math]::Max(1, $r.B - $r.T)
$bmp = New-Object System.Drawing.Bitmap $w, $hgt
$g = [System.Drawing.Graphics]::FromImage($bmp)
$hdc = $g.GetHdc()
[SnapWin]::PrintWindow($h, $hdc, 3) | Out-Null   # PW_CLIENTONLY | PW_RENDERFULLCONTENT
$g.ReleaseHdc($hdc)
$bmp.Save($OutFile, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()
"Saved ${w}x${hgt} -> $OutFile "
