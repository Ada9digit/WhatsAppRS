# Windows helper started by WhatsAppWeb-Blood.exe (hidden). args: 0 = calltop.txt, 1 = icon.ico, 2 = build id
# One copy per build: a helper from an older build sees a different helper.ver and ends itself.
# - keeps the "WhatsApp call" window on top (calltop.txt) and frameless with a drag strip (callframe.txt)
# - gives WhatsApp windows our icon and their own taskbar identity
# Problems are written to top-error.txt next to calltop.txt.
$ver = [string]$args[2]
$m = New-Object System.Threading.Mutex($false, ('WhatsAppWebBloodTopper-' + $ver))
if (-not $m.WaitOne(0)) { exit }
$dir = Split-Path $args[0]
$errf = Join-Path $dir 'top-error.txt'
function Note($t) { try { Add-Content -Path $errf -Value ("{0} {1}" -f (Get-Date -Format s), $t) } catch {} }
Remove-Item $errf -ErrorAction SilentlyContinue

$core = $false
try {
Add-Type @'
using System; using System.Text; using System.Collections.Generic; using System.Runtime.InteropServices;
public class WT {
  delegate bool EP(IntPtr h, IntPtr l);
  [StructLayout(LayoutKind.Sequential)] struct RECT { public int L, T, R, B; }
  [StructLayout(LayoutKind.Sequential)] struct PT { public int X, Y; }
  [DllImport("user32.dll")] static extern bool EnumWindows(EP p, IntPtr l);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] static extern bool IsWindow(IntPtr h);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr h, IntPtr after, int x, int y, int cx, int cy, uint f);
  [DllImport("user32.dll", EntryPoint="GetWindowLongPtrW")] static extern IntPtr GetWL(IntPtr h, int i);
  [DllImport("user32.dll", EntryPoint="SetWindowLongPtrW")] static extern IntPtr SetWL(IntPtr h, int i, IntPtr v);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] static extern bool GetCursorPos(out PT p);
  [DllImport("user32.dll")] static extern short GetAsyncKeyState(int k);
  [DllImport("user32.dll")] static extern bool ReleaseCapture();
  [DllImport("user32.dll")] static extern IntPtr SendMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  static IntPtr call = IntPtr.Zero; static bool frameless = false;
  static Dictionary<long, long> orig = new Dictionary<long, long>();
  public static int Apply(bool top, bool frame) {
    int seen = 0; IntPtr found = IntPtr.Zero;
    EnumWindows((h, l) => { if (!IsWindowVisible(h)) return true; var sb = new StringBuilder(256); GetWindowText(h, sb, 256); var t = sb.ToString();
      if (t.ToLower().Contains("whatsapp")) { seen++; if (t.StartsWith("WhatsApp call")) { found = h;
        SetWindowPos(h, new IntPtr(top ? -1 : -2), 0, 0, 0, 0, 0x13);
        long key = h.ToInt64(); long st = GetWL(h, -16).ToInt64();
        if (frame && !orig.ContainsKey(key)) { orig[key] = st; SetWL(h, -16, new IntPtr(st & ~0xC00000L)); SetWindowPos(h, IntPtr.Zero, 0, 0, 0, 0, 0x27); }
        else if (!frame && orig.ContainsKey(key)) { SetWL(h, -16, new IntPtr(orig[key])); orig.Remove(key); SetWindowPos(h, IntPtr.Zero, 0, 0, 0, 0, 0x27); }
      } }
      return true; }, IntPtr.Zero);
    call = found; frameless = frame;
    return seen;
  }
  // Frameless window: a left-button press in the top strip starts a normal window move.
  public static void Drag() {
    if (!frameless || call == IntPtr.Zero || !IsWindow(call)) return;
    if ((GetAsyncKeyState(1) & 0x8000) == 0) return;
    RECT r; PT p; if (!GetWindowRect(call, out r) || !GetCursorPos(out p)) return;
    if (p.X >= r.L && p.X < r.R && p.Y >= r.T && p.Y < r.T + 36) { ReleaseCapture(); SendMessage(call, 0xA1, new IntPtr(2), IntPtr.Zero); }
  }
}
'@
$core = $true
} catch { Note ("core: " + $_.Exception.Message) }

$brand = $false
try {
Add-Type @'
using System; using System.Text; using System.Collections.Generic; using System.Runtime.InteropServices;
public class WB {
  delegate bool EP(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumWindows(EP p, IntPtr l);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern IntPtr LoadImage(IntPtr i, string n, uint t, int cx, int cy, uint f);
  [DllImport("user32.dll")] static extern IntPtr SendMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  [StructLayout(LayoutKind.Sequential, Pack=4)] struct PK { public Guid f; public uint p; }
  [StructLayout(LayoutKind.Explicit, Size=24)] struct PV { [FieldOffset(0)] public ushort vt; [FieldOffset(8)] public IntPtr p; }
  [ComImport, Guid("886D8EEB-8CF2-4446-8D02-CDBA1DBDCF99"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
  interface IPS { int GetCount(out uint c); int GetAt(uint i, out PK k); int GetValue(ref PK k, out PV v); int SetValue(ref PK k, ref PV v); int Commit(); }
  [DllImport("shell32.dll")] static extern int SHGetPropertyStoreForWindow(IntPtr h, ref Guid r, out IPS ps);
  static HashSet<long> done = new HashSet<long>();
  public static string Err = "";
  public static void Brand(string ico, string id) {
    IntPtr big = LoadImage(IntPtr.Zero, ico, 1, 32, 32, 0x10), small = LoadImage(IntPtr.Zero, ico, 1, 16, 16, 0x10);
    if (big == IntPtr.Zero) { Err = "icon file could not be loaded: " + ico; return; }
    EnumWindows((h, l) => { if (!IsWindowVisible(h) || done.Contains(h.ToInt64())) return true; var sb = new StringBuilder(256); GetWindowText(h, sb, 256);
      if (sb.ToString().ToLower().Contains("whatsapp")) { done.Add(h.ToInt64());
        SendMessage(h, 0x80, new IntPtr(1), big); SendMessage(h, 0x80, IntPtr.Zero, small);
        try { Guid g = new Guid("886D8EEB-8CF2-4446-8D02-CDBA1DBDCF99"); IPS ps; int hr = SHGetPropertyStoreForWindow(h, ref g, out ps); if (hr == 0) { PK k = new PK(); k.f = new Guid("9F4C2855-9F79-4B39-A8D0-E1D42DE1D5F3"); k.p = 5; PV v = new PV(); v.vt = 31; v.p = Marshal.StringToCoTaskMemUni(id); ps.SetValue(ref k, ref v); ps.Commit(); } else { Err = "SHGetPropertyStoreForWindow hr=" + hr; } } catch (Exception e) { Err = "taskbar id: " + e.Message; }
      }
      return true; }, IntPtr.Zero);
  }
}
'@
$brand = $true
} catch { Note ("brand: " + $_.Exception.Message) }

function Flag($name, $default) {
  try { $t = (Get-Content -Raw (Join-Path $dir $name)).Trim(); if ($t.StartsWith('0')) { return $false } else { return $true } } catch { return $default }
}
$idle = 0; $lastErr = ''
Note ('helper started, build ' + $ver)
while ($idle -lt 240) {
  try { if ((Get-Content -Raw (Join-Path $dir 'helper.ver')).Trim() -ne $ver) { break } } catch {}
  $top = Flag 'calltop.txt' $true
  $frame = Flag 'callframe.txt' $true
  if ($brand -and $args[1]) {
    try { [WB]::Brand($args[1], 'WhatsAppWebBlood.App') } catch { Note ("brand run: " + $_.Exception.Message) }
    if ([WB]::Err -ne '' -and [WB]::Err -ne $lastErr) { $lastErr = [WB]::Err; Note $lastErr }
  }
  $seen = 0
  if ($core) { try { $seen = [WT]::Apply($top, $frame) } catch { Note ("apply: " + $_.Exception.Message) } }
  if ($seen -gt 0) { $idle = 0 } else { $idle++ }
  for ($i = 0; $i -lt 25; $i++) { if ($core) { try { [WT]::Drag() } catch {} }; Start-Sleep -Milliseconds 20 }
}
