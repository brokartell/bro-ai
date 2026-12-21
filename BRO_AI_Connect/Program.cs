// BRO AI Connect - verbindet den Windows-Laptop mit BRO AI 2 und dem kleinen BRO AI (Stick)
// Sitzt als Symbol unten rechts in der Taskleiste.

namespace BroAiConnect;

static class Program
{
    public static bool JustUpdated;

    [STAThread]
    static void Main(string[] args)
    {
        JustUpdated = args.Contains("--updated");

        // nur einmal gleichzeitig starten (nach einem Update kurz warten, bis die alte Version zu ist)
        using var mutex = new Mutex(true, "BroAiConnect_einmal", out bool first);
        if (!first)
        {
            if (!JustUpdated) return;
            try { if (!mutex.WaitOne(20000)) return; }
            catch (AbandonedMutexException) { }
        }
        if (JustUpdated) Updater.CleanupOld();

        ApplicationConfiguration.Initialize();
        Application.Run(new TrayApp());
    }
}
