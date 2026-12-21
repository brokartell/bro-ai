using System.Diagnostics;
using System.IO.Compression;
using System.Net.Http.Headers;
using System.Text.Json;

namespace BroAiConnect;

// Sucht neue Versionen im Ordner "update" von github.com/brokartell/bro-ai
// und installiert sie: BRO-Firmware uebers WLAN, BRO AI Connect selbst durch Austauschen der .exe
public static class Updater
{
    const string BaseUrl = "https://raw.githubusercontent.com/brokartell/bro-ai/main/update/";

    static readonly HttpClient web = MakeClient();

    static HttpClient MakeClient()
    {
        var h = new HttpClient { Timeout = TimeSpan.FromMinutes(3) };
        h.DefaultRequestHeaders.UserAgent.Add(new ProductInfoHeaderValue("BRO-AI-Connect", "1"));
        h.DefaultRequestHeaders.CacheControl = new CacheControlHeaderValue { NoCache = true };
        return h;
    }

    public class Release
    {
        public string Notes = "";
        public string Connect = "", Bro2 = "", BroAi = "";          // Versionen aus version.json
        public string ConnectZipUrl = "", Bro2BinUrl = "", BroAiBinUrl = "";
    }

    // null = nichts gefunden oder kein Internet
    public static async Task<Release> CheckAsync()
    {
        try
        {
            string json = await web.GetStringAsync(BaseUrl + "version.json?t=" + DateTime.UtcNow.Ticks);
            using var v = JsonDocument.Parse(json);
            var root = v.RootElement;
            string Get(string key) =>
                root.TryGetProperty(key, out var e) && e.ValueKind == JsonValueKind.String ? e.GetString() ?? "" : "";
            var r = new Release { Connect = Get("connect"), Bro2 = Get("bro_ai_2"), BroAi = Get("bro_ai"), Notes = Get("notes") };
            if (Get("bro_ai_file") != "") r.BroAiBinUrl = BaseUrl + Uri.EscapeDataString(Get("bro_ai_file"));
            if (Get("connect_file") != "") r.ConnectZipUrl = BaseUrl + Uri.EscapeDataString(Get("connect_file"));
            if (Get("bro_ai_2_file") != "") r.Bro2BinUrl = BaseUrl + Uri.EscapeDataString(Get("bro_ai_2_file"));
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
    public static async Task<string> SendFirmwareAsync(string ip, string token, byte[] bin, string fileName = "BRO_AI_2.bin")
    {
        try
        {
            using var http = new HttpClient { Timeout = TimeSpan.FromMinutes(3) };
            using var form = new MultipartFormDataContent();
            var file = new ByteArrayContent(bin);
            // so wie ein Browser es schickt: erst der Name (in Anfuehrungszeichen), dann der Typ
            file.Headers.ContentDisposition = new ContentDispositionHeaderValue("form-data")
            { Name = "\"firmware\"", FileName = $"\"{fileName}\"" };
            file.Headers.ContentType = new MediaTypeHeaderValue("application/octet-stream");
            form.Add(file);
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
