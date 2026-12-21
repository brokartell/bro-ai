using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Text.Json;

namespace BroAiConnect;

// Sucht kleine BROs (BRO AI ab Firmware 13.0) im Heimnetz:
// fragt jede Adresse im eigenen Netz kurz nach /api/info (nur wenn man "suchen" klickt).
public static class Discovery
{
    public class Found
    {
        public string Ip = "", Host = "", Version = "", Pc = "";
        public bool Paired;
        public override string ToString() =>
            $"{Host} ({Ip}) – v{Version}" + (Paired ? $" – gekoppelt mit {(Pc == "" ? "einem Laptop" : Pc)}" : " – frei");
    }

    public static async Task<List<Found>> FindBroAisAsync()
    {
        var targets = new List<string>();
        foreach (var ni in NetworkInterface.GetAllNetworkInterfaces())
        {
            if (ni.OperationalStatus != OperationalStatus.Up || ni.NetworkInterfaceType == NetworkInterfaceType.Loopback) continue;
            var props = ni.GetIPProperties();
            if (!props.GatewayAddresses.Any(g => g.Address.AddressFamily == AddressFamily.InterNetwork)) continue;
            foreach (var ua in props.UnicastAddresses)
            {
                if (ua.Address.AddressFamily != AddressFamily.InterNetwork) continue;
                int prefix = ua.PrefixLength < 22 ? 24 : ua.PrefixLength;   // grosse Netze: nur die eigenen 256 Adressen
                uint ip = ToUint(ua.Address), mask = prefix == 0 ? 0 : uint.MaxValue << (32 - prefix);
                uint net = ip & mask, count = ~mask;
                if (prefix < 22 || count > 1024) { net = ip & 0xFFFFFF00; count = 255; }
                for (uint h = 1; h < count; h++)
                {
                    uint a = net + h;
                    if (a != ip) targets.Add(FromUint(a));
                }
            }
        }

        var found = new List<Found>();
        using var http = new HttpClient(new HttpClientHandler { UseProxy = false }) { Timeout = TimeSpan.FromMilliseconds(1500) };
        using var gate = new SemaphoreSlim(64);
        var tasks = targets.Distinct().Select(async t =>
        {
            await gate.WaitAsync();
            try
            {
                string body = await http.GetStringAsync($"http://{t}/api/info");
                var j = JsonDocument.Parse(body).RootElement;
                if (StickClient.Str(j, "name") != "BRO AI") return;
                var f = new Found
                {
                    Ip = t, Host = StickClient.Str(j, "host"), Version = StickClient.Str(j, "version"),
                    Pc = StickClient.Str(j, "pc"),
                    Paired = j.TryGetProperty("paired", out var p) && p.ValueKind == JsonValueKind.True,
                };
                lock (found) found.Add(f);
            }
            catch { }
            finally { gate.Release(); }
        });
        await Task.WhenAll(tasks);
        return found.OrderBy(f => f.Host).ToList();
    }

    static uint ToUint(IPAddress a) { var b = a.GetAddressBytes(); return (uint)(b[0] << 24 | b[1] << 16 | b[2] << 8 | b[3]); }
    static string FromUint(uint u) => $"{u >> 24}.{(u >> 16) & 255}.{(u >> 8) & 255}.{u & 255}";
}
