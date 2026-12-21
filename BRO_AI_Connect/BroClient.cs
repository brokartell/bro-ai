using System.Net;
using System.Net.Sockets;
using System.Text.Json;

namespace BroAiConnect;

// Spricht mit BRO AI 2 ueber seine kleine Schnittstelle (http://bro-ai-2.local/api/...)
public class BroClient
{
    readonly HttpClient http = new() { Timeout = TimeSpan.FromSeconds(4) };
    public string Ip { get; private set; } = "";

    public class Answer
    {
        public int Code;          // 0 = nicht erreichbar
        public JsonElement Json;
        public bool Ok => Code >= 200 && Code < 300;
        public string Str(string key) =>
            Json.ValueKind == JsonValueKind.Object && Json.TryGetProperty(key, out var v) && v.ValueKind == JsonValueKind.String
                ? v.GetString() : "";
    }

    // BRO im Netz suchen: erst ueber den Namen, sonst die zuletzt bekannte Adresse
    public async Task<bool> FindAsync(Settings s)
    {
        string ip = "";
        if (IPAddress.TryParse(s.Host, out var direct))
        {
            ip = direct.ToString();
        }
        else
        {
            try
            {
                var task = Dns.GetHostAddressesAsync(s.Host);
                if (await Task.WhenAny(task, Task.Delay(3000)) == task)
                    ip = task.Result.FirstOrDefault(a => a.AddressFamily == AddressFamily.InterNetwork)?.ToString() ?? "";
            }
            catch { }
        }

        foreach (var candidate in new[] { ip, s.LastIp }.Where(x => !string.IsNullOrEmpty(x)).Distinct())
        {
            Ip = candidate;
            var info = await GetAsync("/api/info");
            if (info.Ok && info.Str("name") == "BRO AI 2")
            {
                if (s.LastIp != candidate) { s.LastIp = candidate; s.Save(); }
                return true;
            }
        }
        Ip = "";
        return false;
    }

    public async Task<Answer> GetAsync(string pathAndQuery)
    {
        var a = new Answer();
        if (string.IsNullOrEmpty(Ip)) return a;
        try
        {
            using var r = await http.GetAsync($"http://{Ip}{pathAndQuery}");
            a.Code = (int)r.StatusCode;
            var body = await r.Content.ReadAsStringAsync();
            try { a.Json = JsonDocument.Parse(body).RootElement.Clone(); } catch { }
        }
        catch { a.Code = 0; }
        return a;
    }

    // fuer Herunterfahren: schnell und ohne auf die Oberflaeche zu warten
    public void SendBlocking(string pathAndQuery, int timeoutMs)
    {
        if (string.IsNullOrEmpty(Ip)) return;
        try { Task.Run(() => GetAsync(pathAndQuery)).Wait(timeoutMs); } catch { }
    }

    public static string Q(string s) => Uri.EscapeDataString(s ?? "");
}
