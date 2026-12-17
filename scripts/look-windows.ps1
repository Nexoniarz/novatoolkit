# Photographs the example screen-reader-check on a real Windows (in CI): the window,
# its menu and toast while they open. Usage: look-windows.ps1 <exe> <folder>
param($exe, $out)
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class U {
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr a, int x, int y, int w, int c, uint f);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, int[] p);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint f, uint x, uint y, uint d, IntPtr e);
}
"@
[U]::SetProcessDPIAware() | Out-Null
New-Item -ItemType Directory -Force $out | Out-Null
$p = Start-Process $exe -PassThru
for ($i = 0; $i -lt 100 -and $p.MainWindowHandle -eq 0; $i++) { Start-Sleep -Milliseconds 100; $p.Refresh() }
$h = $p.MainWindowHandle
[U]::SetWindowPos($h, [IntPtr](-1), 40, 20, 0, 0, 1) | Out-Null
[U]::SetForegroundWindow($h) | Out-Null
Start-Sleep 1
[int[]]$o = 0, 0; [U]::ClientToScreen($h, $o) | Out-Null
function Take($name, $n = 1) {
  $all = @()
  for ($i = 0; $i -lt $n; $i++) {
    $b = New-Object Drawing.Bitmap 420, 690
    $g = [Drawing.Graphics]::FromImage($b); $g.CopyFromScreen($o[0] - 10, $o[1] - 10, 0, 0, $b.Size); $g.Dispose()
    $all += $b
  }
  for ($i = 0; $i -lt $n; $i++) { $all[$i].Save((Join-Path $out ("{0}-{1:d2}.png" -f $name, $i))) }
}
function Click($x, $y) {
  [U]::SetCursorPos($o[0] + $x, $o[1] + $y) | Out-Null; Start-Sleep -Milliseconds 200
  [U]::mouse_event(2, 0, 0, 0, 0); Start-Sleep -Milliseconds 30; [U]::mouse_event(4, 0, 0, 0, 0)
}
Take "window"
Click 45 267; Take "switch" 12
Start-Sleep 1; Take "after-switch"
Click 200 360; Take "menu" 12
[U]::SetCursorPos($o[0] + 200, $o[1] + 420) | Out-Null; Take "menu-hover" 8
Click 200 420; Start-Sleep -Milliseconds 300
Click 200 543; Take "toast" 20
Stop-Process $p
