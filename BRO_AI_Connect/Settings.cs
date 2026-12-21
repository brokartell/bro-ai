using System.Security.Cryptography;
using System.Text;
using System.Text.Json;

namespace BroAiConnect;

// Einstellungen in %AppData%\BRO AI Connect\settings.json
// Der Kopplungs-Schluessel wird mit Windows verschluesselt (nur dieser Benutzer kann ihn lesen).
public class Settings
{
    public string Host { get; set; } = "bro-ai-2.local";
    public string LastIp { get; set; } = "";
    public string TokenProtected { get; set; } = "";
    public string StickHost { get; set; } = "";          // Name oder IP von BRO AI, leer = nicht steuern
    public string StickLastIp { get; set; } = "";
    public string StickTokenProtected { get; set; } = "";
    public int LookMinutes { get; set; } = 5;            // ohne Eingabe: BRO sucht dich
    public int SleepMinutes { get; set; } = 10;          // ohne Eingabe: BRO schlaeft, Arbeitszeit zurueck auf 0
    public int WorkLimitMinutes { get; set; } = 120;     // Pause-Erinnerung
    public bool FirstRunDone { get; set; } = false;

    public static string Folder =>
        Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "BRO AI Connect");
    static string FilePath => Path.Combine(Folder, "settings.json");

    public static Settings Load()
    {
        try
        {
            if (File.Exists(FilePath))
                return JsonSerializer.Deserialize<Settings>(File.ReadAllText(FilePath)) ?? new Settings();
        }
        catch { }
        return new Settings();
    }

    public void Save()
    {
        Directory.CreateDirectory(Folder);
        File.WriteAllText(FilePath, JsonSerializer.Serialize(this, new JsonSerializerOptions { WriteIndented = true }));
    }

    public string GetToken()
    {
        if (string.IsNullOrEmpty(TokenProtected)) return "";
        try
        {
            var data = ProtectedData.Unprotect(Convert.FromBase64String(TokenProtected), null, DataProtectionScope.CurrentUser);
            return Encoding.UTF8.GetString(data);
        }
        catch { return ""; }
    }

    public void SetToken(string token)
    {
        TokenProtected = Protect(token);
        Save();
    }

    // Schluessel fuer BRO AI (klein)
    public string GetStickToken() => Unprotect(StickTokenProtected);

    public void SetStickToken(string token)
    {
        StickTokenProtected = Protect(token);
        Save();
    }

    static string Protect(string token) => string.IsNullOrEmpty(token)
        ? ""
        : Convert.ToBase64String(ProtectedData.Protect(Encoding.UTF8.GetBytes(token), null, DataProtectionScope.CurrentUser));

    static string Unprotect(string data)
    {
        if (string.IsNullOrEmpty(data)) return "";
        try { return Encoding.UTF8.GetString(ProtectedData.Unprotect(Convert.FromBase64String(data), null, DataProtectionScope.CurrentUser)); }
        catch { return ""; }
    }
}
