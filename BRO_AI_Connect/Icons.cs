using System.Drawing.Drawing2D;
using System.Runtime.InteropServices;

namespace BroAiConnect;

// BRO-Gesicht als Symbol: tuerkis = verbunden, grau = nicht verbunden
static class Icons
{
    [DllImport("user32.dll")]
    static extern bool DestroyIcon(IntPtr handle);

    public static Icon Make(bool on)
    {
        using var bmp = new Bitmap(32, 32);
        using (var g = Graphics.FromImage(bmp))
        {
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.Clear(Color.Transparent);
            using var bg = new SolidBrush(Color.FromArgb(10, 14, 20));
            FillRound(g, bg, 1, 3, 30, 26, 7);
            var eye = on ? Color.FromArgb(0, 255, 255) : Color.FromArgb(120, 130, 140);
            using var eb = new SolidBrush(eye);
            FillRound(g, eb, 6, 8, 8, 13, 3);
            FillRound(g, eb, 18, 8, 8, 13, 3);
            using var pb = new SolidBrush(Color.Black);
            g.FillEllipse(pb, 8, 13, 4, 4);
            g.FillEllipse(pb, 20, 13, 4, 4);
        }
        IntPtr h = bmp.GetHicon();
        var icon = (Icon)Icon.FromHandle(h).Clone();
        DestroyIcon(h);
        return icon;
    }

    static void FillRound(Graphics g, Brush b, float x, float y, float w, float h, float r)
    {
        using var p = new GraphicsPath();
        p.AddArc(x, y, r * 2, r * 2, 180, 90);
        p.AddArc(x + w - r * 2, y, r * 2, r * 2, 270, 90);
        p.AddArc(x + w - r * 2, y + h - r * 2, r * 2, r * 2, 0, 90);
        p.AddArc(x, y + h - r * 2, r * 2, r * 2, 90, 90);
        p.CloseFigure();
        g.FillPath(b, p);
    }
}
