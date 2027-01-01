# The WinUAE window: screenshots, and protection from the user's keys and clicks.
# Used by run-uae.ps1 and run-amigabasic.ps1.
Add-Type -ReferencedAssemblies System.Drawing @'
using System; using System.Drawing; using System.Runtime.InteropServices;
public static class Mb5Shot {
    [StructLayout(LayoutKind.Sequential)] struct R { public int l, t, r, b; }
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out R r);
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern bool EnableWindow(IntPtr h, bool on);
    [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr h, int cmd);
    /* Keys and clicks of the user must not get into the test, and the test must
       not take the focus away: disable the window; if it is in front, minimise
       it (Windows then activates the previous window) and show it again without
       activating it. */
    public static void Shield(IntPtr h) {
        if (h == IntPtr.Zero) return;
        EnableWindow(h, false);
        if (GetForegroundWindow() == h) { ShowWindow(h, 7); ShowWindow(h, 4); }
    }
    public static void Unshield(IntPtr h) { if (h != IntPtr.Zero) EnableWindow(h, true); }
    [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
    public static bool Save(IntPtr h, string file) {
        R r; if (!GetWindowRect(h, out r) || r.r <= r.l || r.b <= r.t) return false;
        using (Bitmap b = new Bitmap(r.r - r.l, r.b - r.t)) {
            bool ok;
            using (Graphics g = Graphics.FromImage(b)) {
                IntPtr dc = g.GetHdc();
                ok = PrintWindow(h, dc, 2);          /* PW_RENDERFULLCONTENT */
                g.ReleaseHdc(dc);
            }
            b.Save(file, System.Drawing.Imaging.ImageFormat.Png);
            return ok;
        }
    }
}
'@
