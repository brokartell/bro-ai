namespace BroAiConnect;

// Protokoll in %AppData%\BRO AI Connect\log.txt (wie bro_ai_log.txt)
// Ueber 500 KB wird die Datei zu log_alt.txt, es gibt also hoechstens zwei Dateien.
public static class Log
{
    static readonly object lockObj = new();
    public static string FilePath => Path.Combine(Settings.Folder, "log.txt");

    public static void Write(string text)
    {
        lock (lockObj)
        {
            try
            {
                Directory.CreateDirectory(Settings.Folder);
                var f = new FileInfo(FilePath);
                if (f.Exists && f.Length > 500 * 1024)
                {
                    string old = Path.Combine(Settings.Folder, "log_alt.txt");
                    if (File.Exists(old)) File.Delete(old);
                    File.Move(FilePath, old);
                }
                File.AppendAllText(FilePath, DateTime.Now.ToString("dd.MM.yyyy HH:mm:ss") + "  " + text + Environment.NewLine);
            }
            catch { }
        }
    }
}
