namespace BroAiConnect;

// Spricht mit dem kleinen BRO (M5StickC Plus2) wie bisher bro_ai.py:
// einfache Befehle wie http://<IP>/active, /look, /sleep, /break, /angry, /shutdown
public class StickClient
{
    // direkt zum Stick, ohne Proxy-Einstellungen von Windows
    readonly HttpClient http = new(new HttpClientHandler { UseProxy = false }) { Timeout = TimeSpan.FromSeconds(3) };

    public string Host = "";
    public bool? Online { get; private set; } = null;   // null = noch unbekannt
    public bool Enabled => !string.IsNullOrWhiteSpace(Host);

    public async Task<bool> SendAsync(string command)
    {
        if (!Enabled) return false;
        bool ok;
        try
        {
            using var r = await http.GetAsync($"http://{Host}/{command}");
            ok = r.IsSuccessStatusCode;
        }
        catch { ok = false; }

        if (Online != ok)
        {
            Log.Write(ok ? "Verbindung zum kleinen BRO ist da." : $"Keine Verbindung zum kleinen BRO ({command}).");
            Online = ok;
        }
        return ok;
    }

    // fuer Herunterfahren / Standby: kurz und ohne auf die Oberflaeche zu warten
    public Task SendQuick(string command) => Enabled ? Task.Run(() => SendAsync(command)) : Task.CompletedTask;

    public void Reset() => Online = null;
}
