using System.Net;
using System.Net.Sockets;
using System.Text.Json;

namespace BroAiConnect;

// Spricht mit dem kleinen BRO AI (M5StickC Plus2).
// Ab Firmware 13.0: gekoppelt mit Schluessel ueber /api/state (wie BRO AI 2), Updates uebers WLAN.
// Aeltere Firmware (bis 12.0) oder noch nicht gekoppelt: einfache Befehle wie bisher bro_ai.py
// (http://<IP>/active, /look, /sleep, /break, /angry, /shutdown).
public class StickClient
{
    // direkt zum Stick, ohne Proxy-Einstellungen von Windows
    readonly HttpClient http = new(new HttpClientHandler { UseProxy = false }) { Timeout = TimeSpan.FromSeconds(3) };

    public string Host = "";        // Name (bro-ai-xxxx.local) oder IP
    public string Ip { get; private set; } = "";
    public string Token = "";       // Kopplungs-Schluessel (nur Firmware 13.0+)
    public bool Smart { get; private set; }    // Firmware 13.0+ (kann koppeln und Updates)
    public bool Ota { get; private set; }
    public string Version { get; private set; } = "";
    public bool TokenRejected;      // BRO kennt den Schluessel nicht mehr
    public bool? Online { get; private set; } = null;   // null = noch unbekannt
    public bool Enabled => !string.IsNullOrWhiteSpace(Host);
    public bool UseApi => Smart && Token != "";

    public void SetFound(string ip, string version)
    {
        Ip = ip; Smart = true; Ota = true; Version = version;
    }

    // BRO im Netz suchen: erst ueber den Namen, sonst die zuletzt bekannte Adresse
    public async Task<bool> FindAsync(Settings s)
    {
        if (!Enabled) return false;
        string ip = "";
        if (IPAddress.TryParse(Host, out var direct)) ip = direct.ToString();
        else
        {
            try
            {
                var task = Dns.GetHostAddressesAsync(Host);
                if (await Task.WhenAny(task, Task.Delay(3000)) == task)
                    ip = task.Result.FirstOrDefault(a => a.AddressFamily == AddressFamily.InterNetwork)?.ToString() ?? "";
            }
            catch { }
        }

        foreach (var c in new[] { ip, s.StickLastIp }.Where(x => !string.IsNullOrEmpty(x)).Distinct())
        {
            var info = await GetJsonAsync($"http://{c}/api/info");
            if (info.code == 200 && Str(info.json, "name") == "BRO AI")
            {
                Ip = c; Smart = true; Version = Str(info.json, "version");
                Ota = info.json.TryGetProperty("ota", out var o) && o.ValueKind == JsonValueKind.True;
                Remember(s, c);
                return true;
            }
            // aeltere Firmware: antwortet auf "/" mit "BRO AI 12.0 ONLINE!"
            try
            {
                using var r = await http.GetAsync($"http://{c}/");
                string body = await r.Content.ReadAsStringAsync();
                if (r.IsSuccessStatusCode && body.StartsWith("BRO AI"))
                {
                    Ip = c; Smart = false; Ota = false;
                    var parts = body.Split(' ');
                    Version = parts.Length > 2 ? parts[2] : "";
                    Remember(s, c);
                    return true;
                }
            }
            catch { }
        }
        Ip = "";
        SetOnline(false, "suchen");
        return false;
    }

    static void Remember(Settings s, string ip)
    {
        if (s.StickLastIp != ip) { s.StickLastIp = ip; s.Save(); }
    }

    // Zustand des Smart Work Timers schicken: work, look, idle, break, angry, shutdown
    public async Task<bool> SendAsync(string state)
    {
        if (!Enabled || Ip == "") { SetOnline(false, state); return false; }
        bool ok;
        if (UseApi)
        {
            string mode = state switch { "work" => "active", "idle" => "sleep", _ => state };
            var a = await GetJsonAsync($"http://{Ip}/api/state?mode={mode}&token={Uri.EscapeDataString(Token)}");
            if (a.code == 403) { TokenRejected = true; Token = ""; }
            ok = a.code == 200;
        }
        else
        {
            string cmd = state switch
            {
                "idle" => "sleep", "look" => "look", "break" => "break", "angry" => "angry",
                "shutdown" => "shutdown", _ => "active",
            };
            try
            {
                using var r = await http.GetAsync($"http://{Ip}/{cmd}");
                ok = r.IsSuccessStatusCode;
            }
            catch { ok = false; }
        }
        SetOnline(ok, state);
        return ok;
    }

    public async Task<bool> SayAsync(string text)
    {
        if (!UseApi || Ip == "") return false;
        var a = await GetJsonAsync($"http://{Ip}/api/say?text={Uri.EscapeDataString(text)}&token={Uri.EscapeDataString(Token)}");
        return a.code == 200;
    }

    public async Task UnpairAsync()
    {
        if (UseApi && Ip != "") await GetJsonAsync($"http://{Ip}/api/unpair?token={Uri.EscapeDataString(Token)}");
        Token = "";
    }

    public async Task<string> InfoVersionAsync()
    {
        if (Ip == "") return "";
        var info = await GetJsonAsync($"http://{Ip}/api/info");
        return info.code == 200 ? Str(info.json, "version") : "";
    }

    void SetOnline(bool ok, string what)
    {
        if (Online != ok)
        {
            Log.Write(ok ? "Verbindung zu BRO AI ist da." : $"Keine Verbindung zu BRO AI ({what}).");
            Online = ok;
        }
    }

    // fuer Herunterfahren / Standby: kurz und ohne auf die Oberflaeche zu warten
    public Task SendQuick(string state) => Enabled ? Task.Run(() => SendAsync(state)) : Task.CompletedTask;

    public void Reset() { Online = null; Ip = ""; }

    async Task<(int code, JsonElement json)> GetJsonAsync(string url)
    {
        try
        {
            using var r = await http.GetAsync(url);
            string body = await r.Content.ReadAsStringAsync();
            JsonElement j = default;
            try { j = JsonDocument.Parse(body).RootElement.Clone(); } catch { }
            return ((int)r.StatusCode, j);
        }
        catch { return (0, default); }
    }

    public static string Str(JsonElement j, string key) =>
        j.ValueKind == JsonValueKind.Object && j.TryGetProperty(key, out var v) && v.ValueKind == JsonValueKind.String
            ? v.GetString() ?? "" : "";
}
