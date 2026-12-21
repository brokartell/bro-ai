using System.Diagnostics;
using System.IO.Compression;
using System.Net.Http.Headers;
using System.Text.Json;

namespace BroAiConnect;

// Sucht neue Versionen auf GitHub (github.com/brokartell/bro-ai, "Releases")
// und installiert sie: BRO-Firmware uebers WLAN, BRO AI Connect selbst durch Austauschen der .exe
public static class Updater
{
    const string LatestUrl = "https://api.github.com/repos/brokartell/bro-ai/releases/latest";

    static readonly HttpClient web = MakeClient();

    static HttpClient MakeClient()
    {
        var h = new HttpClient { Timeout = TimeSpan.FromMinutes(3) };
        h.DefaultRequestHeaders.UserAgent.Add(new ProductInfoHeaderValue("BRO-AI-Connect", "1"));
        return h;
    }

    public class Release
    {
        public string Name = "", Notes = "";
        public string Connect = "", Bro2 = "";          // Versionen aus version.json
        public string ConnectZipUrl = "", Bro2BinUrl = "";
    }

    // null = nichts gefunden oder kein Internet
    public static async Task<Release> CheckAsync()
    {
        try
        {
            using var doc = JsonDocument.Parse(await web.GetStringAsync(LatestUrl));
            var root = doc.RootElement;
            var r = new Release
            {
                Name = root.TryGetProperty("name", out var n) ? n.GetString() ?? "" : "",
                Notes = root.TryGetProperty("body", out var b) ? b.GetString() ?? "" : "",
            };
            string versionUrl = "";
            foreach (var a in root.GetProperty("assets").EnumerateArray())
            {
                string name = a.GetProperty("name").GetString() ?? "";
                string url = a.GetProperty("browser_download_url").GetString() ?? "";
                if (name == "version.json") versionUrl = url;
                else if (name == "BRO_AI_Connect.zip") r.ConnectZipUrl = url;
                else if (name == "BRO_AI_2.bin") r.Bro2BinUrl = url;
            }
            if (versionUrl == "") return null;
            using var v = JsonDocument.Parse(await web.GetStringAsync(versionUrl));
            if (v.RootElement.TryGetProperty("connect", out var c)) r.Connect = c.GetString() ?? "";
            if (v.RootElement.TryGetProperty("bro_ai_2", out var f)) r.Bro2 = f.GetString() ?? "";
            return r;
        }
        catch { return null; }
    }

    // ist a neuer als b?  ("0.10" ist neuer als "0.9")
    public static bool Newer(string a, string b)
    {
        static Version P(string s)
        {
            s = (s ?? "").Trim().TrimStart('v', 'V');
            if (!s.Contains('.')) s += ".0";
            return Version.TryParse(s, out var v) ? v : new Version(0, 0);
        }
        return P(a) > P(b);
    }

    public static Task<byte[]> DownloadAsync(string url) => web.GetByteArrayAsync(url);

    // neue Firmware an BRO schicken (er prueft den Kopplungs-Schluessel)
    public static async Task<string> SendFirmwareAsync(string ip, string token, byte[] bin)
    {
        try
        {
            using var http = new HttpClient { Timeout = TimeSpan.FromMinutes(3) };
            using var form = new MultipartFormDataContent();
            var file = new ByteArrayContent(bin);
            file.Headers.ContentType = new MediaTypeHeaderValue("application/octet-stream");
            form.Add(file, "firmware", "BRO_AI_2.bin");
            using var r = await http.PostAsync(
                $"http://{ip}/api/update?token={Uri.EscapeDataString(token)}&size={bin.Length}", form);
            if (r.IsSuccessStatusCode) return "";
            string body = await r.Content.ReadAsStringAsync();
            return $"BRO meldet Fehler {(int)r.StatusCode}: {body}";
        }
        catch (Exception e) { return "Verbindung zu BRO abgebrochen: " + e.Message; }
    }

    // die laufende .exe durch die neue ersetzen und neu starten
    // (eine laufende .exe darf unter Windows umbenannt, aber nicht ueberschrieben werden)
    public static string ReplaceSelf(byte[] zipBytes)
    {
        string exe = Environment.ProcessPath;
        string fresh = exe + ".new", old = exe + ".old";
        try
        {
            using (var zip = new ZipArchive(new MemoryStream(zipBytes)))
            {
                var entry = zip.Entries.FirstOrDefault(e => e.Name.EndsWith(".exe", StringComparison.OrdinalIgnoreCase));
                if (entry == null) return "In der ZIP ist keine .exe.";
                entry.ExtractToFile(fresh, true);
            }
            if (File.Exists(old)) File.Delete(old);
            File.Move(exe, old);
            try { File.Move(fresh, exe); }
            catch { File.Move(old, exe); throw; }   // zurueck, falls es nicht klappt
            Process.Start(new ProcessStartInfo(exe, "--updated") { UseShellExecute = false });
            return "";
        }
        catch (Exception e)
        {
            try { if (File.Exists(fresh)) File.Delete(fresh); } catch { }
            return "Konnte die .exe nicht austauschen: " + e.Message;
        }
    }

    // nach dem Update: alte .exe wegraeumen
    public static void CleanupOld()
    {
        string old = Environment.ProcessPath + ".old";
        for (int i = 0; i < 10 && File.Exists(old); i++)
        {
            try { File.Delete(old); } catch { Thread.Sleep(500); }
        }
    }
}
