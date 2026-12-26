using System.Globalization;
using System.Net.NetworkInformation;
using System.Runtime.InteropServices;

namespace BroAiConnect;

// Werte fuer die App "PC-Info" auf BRO AI 2 (ab Firmware 2.0):
// Prozessor, Arbeitsspeicher, Festplatte C:, Laptop-Akku, Netz und wie lange der Laptop laeuft.
// Alles ohne Administrator-Rechte (Temperaturen gibt Windows so nicht heraus).
public class PcStats
{
    [StructLayout(LayoutKind.Sequential)]
    struct FILETIME { public uint Low, High; public ulong Value => ((ulong)High << 32) | Low; }

    [DllImport("kernel32.dll")]
    static extern bool GetSystemTimes(out FILETIME idle, out FILETIME kernel, out FILETIME user);

    [StructLayout(LayoutKind.Sequential)]
    class MemStatus
    {
        public uint Length = (uint)Marshal.SizeOf<MemStatus>();
        public uint MemoryLoad;
        public ulong TotalPhys, AvailPhys, TotalPageFile, AvailPageFile, TotalVirtual, AvailVirtual, AvailExtendedVirtual;
    }

    [DllImport("kernel32.dll")]
    static extern bool GlobalMemoryStatusEx([In, Out] MemStatus m);

    ulong lastIdle, lastTotal;
    long lastRx = -1, lastTx = -1;
    DateTime lastNet;

    // fertiger Teil fuer die Adresse: &cpu=..&ram=..&disk=..&bat=..&ac=..&down=..&up=..&upt=..
    public string Query()
    {
        var inv = CultureInfo.InvariantCulture;
        return $"&cpu={Cpu()}&ram={Ram()}&disk={Disk()}{Battery()}" +
               Net(inv) + $"&upt={Environment.TickCount64 / 60000}";
    }

    int Cpu()
    {
        try
        {
            if (!GetSystemTimes(out var idle, out var kernel, out var user)) return -1;
            ulong i = idle.Value, total = kernel.Value + user.Value;   // "kernel" enthaelt die Leerlaufzeit
            ulong di = i - lastIdle, dt = total - lastTotal;
            bool first = lastTotal == 0;
            lastIdle = i; lastTotal = total;
            if (first || dt == 0) return 0;
            return (int)Math.Clamp(Math.Round(100.0 * (dt - di) / dt), 0, 100);
        }
        catch { return -1; }
    }

    static int Ram()
    {
        try
        {
            var m = new MemStatus();
            return GlobalMemoryStatusEx(m) ? (int)m.MemoryLoad : -1;
        }
        catch { return -1; }
    }

    static int Disk()
    {
        try
        {
            var d = new DriveInfo("C");
            if (!d.IsReady || d.TotalSize == 0) return -1;
            return (int)Math.Round(100.0 * (d.TotalSize - d.AvailableFreeSpace) / d.TotalSize);
        }
        catch { return -1; }
    }

    static string Battery()
    {
        try
        {
            var p = SystemInformation.PowerStatus;
            if (p.BatteryChargeStatus.HasFlag(BatteryChargeStatus.NoSystemBattery) || p.BatteryLifePercent > 1) return "&bat=-1";
            int pct = (int)Math.Round(p.BatteryLifePercent * 100);
            int ac = p.PowerLineStatus == PowerLineStatus.Online ? 1 : 0;
            return $"&bat={pct}&ac={ac}";
        }
        catch { return "&bat=-1"; }
    }

    // Netz: Bytes seit dem letzten Mal -> kB pro Sekunde (alle aktiven Adapter zusammen)
    string Net(CultureInfo inv)
    {
        try
        {
            long rx = 0, tx = 0;
            foreach (var n in NetworkInterface.GetAllNetworkInterfaces())
            {
                if (n.OperationalStatus != OperationalStatus.Up) continue;
                if (n.NetworkInterfaceType is NetworkInterfaceType.Loopback or NetworkInterfaceType.Tunnel) continue;
                var s = n.GetIPStatistics();
                rx += s.BytesReceived;
                tx += s.BytesSent;
            }
            var now = DateTime.Now;
            double sec = (now - lastNet).TotalSeconds;
            string r = "";
            if (lastRx >= 0 && sec > 0.5 && rx >= lastRx && tx >= lastTx)
            {
                double down = (rx - lastRx) / 1000.0 / sec, up = (tx - lastTx) / 1000.0 / sec;
                r = "&down=" + down.ToString("0.0", inv) + "&up=" + up.ToString("0.0", inv);
            }
            lastRx = rx; lastTx = tx; lastNet = now;
            return r;
        }
        catch { return ""; }
    }
}
