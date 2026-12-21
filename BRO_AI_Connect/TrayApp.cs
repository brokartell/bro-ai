using System.Diagnostics;
using System.Runtime.InteropServices;
using Microsoft.Win32;

namespace BroAiConnect;

// Das Symbol unten rechts mit Menue und die ganze Logik
public class TrayApp : ApplicationContext
{
    const string AppName = "BRO AI Connect";
    public const string Version = "0.2.1";
    const string RunKey = @"Software\Microsoft\Windows\CurrentVersion\Run";

    enum Status { Searching, NotFound, NotPaired, Pairing, Connected }
    enum Balloon { None, Pair, Update }

    readonly Settings settings = Settings.Load();
    readonly BroClient bro = new();
    readonly NotifyIcon tray = new();
    readonly System.Windows.Forms.Timer timer = new() { Interval = 30000 };   // alle 30 s melden
    readonly System.Windows.Forms.Timer updateTimer = new() { Interval = 60000 };   // erste Update-Suche nach 1 Minute

    readonly ToolStripMenuItem miStatus = new() { Enabled = false };
    readonly ToolStripMenuItem miPair = new("Mit BRO koppeln...");
    readonly ToolStripMenuItem miUnpair = new("Entkoppeln");
    readonly ToolStripMenuItem miSay = new("Text an BRO senden...");
    readonly ToolStripMenuItem miWeb = new("Testseite im Browser öffnen");
    readonly ToolStripMenuItem miAddress = new("BRO-Adresse ändern...");
    readonly ToolStripMenuItem miUpdate = new("Nach Updates suchen...");
    readonly ToolStripMenuItem miAutostart = new("Mit Windows starten") { CheckOnClick = true };
    readonly ToolStripMenuItem miExit = new("Beenden");

    readonly Icon iconOn = Icons.Make(true), iconOff = Icons.Make(false);

    Status status = Status.Searching;
    string broVersion = "";
    string lastMode = "";
    bool locked = false, sleeping = false, busy = false, pairOfferShown = false;
    bool broOta = false, updating = false;
    string notifiedUpdate = "";
    Balloon balloon = Balloon.None;

    public TrayApp()
    {
        SynchronizationContext.SetSynchronizationContext(new WindowsFormsSynchronizationContext());

        var menu = new ContextMenuStrip();
        menu.Items.AddRange(new ToolStripItem[] {
            miStatus, new ToolStripSeparator(),
            miPair, miUnpair, miSay, miWeb, miAddress, new ToolStripSeparator(),
            miUpdate, new ToolStripSeparator(),
            miAutostart, miExit });
        miPair.Click += async (_, _) => await PairAsync();
        miUnpair.Click += async (_, _) => await UnpairAsync();
        miSay.Click += async (_, _) => await SayAsync();
        miWeb.Click += (_, _) => OpenTestPage();
        miAddress.Click += async (_, _) => await ChangeAddressAsync();
        miUpdate.Click += async (_, _) => await UpdateAsync(manual: true);
        miAutostart.Click += (_, _) => SetAutostart(miAutostart.Checked);
        miExit.Click += (_, _) => ExitApp();

        tray.ContextMenuStrip = menu;
        tray.Icon = iconOff;
        tray.Text = AppName;
        tray.Visible = true;
        tray.BalloonTipClicked += async (_, _) =>
        {
            if (balloon == Balloon.Pair && status == Status.NotPaired) await PairAsync();
            else if (balloon == Balloon.Update) await UpdateAsync(manual: true);
        };
        tray.MouseClick += (_, e) => { if (e.Button == MouseButtons.Left) ShowStatusBalloon(); };

        // beim allerersten Start: Autostart einschalten
        if (!settings.FirstRunDone)
        {
            SetAutostart(true);
            settings.FirstRunDone = true;
            settings.Save();
        }
        miAutostart.Checked = IsAutostart();

        // Windows-Ereignisse: sperren, Standby, herunterfahren
        SystemEvents.SessionSwitch += OnSessionSwitch;
        SystemEvents.PowerModeChanged += OnPowerModeChanged;
        SystemEvents.SessionEnding += OnSessionEnding;

        timer.Tick += async (_, _) => await TickAsync();
        timer.Start();
        updateTimer.Tick += async (_, _) =>
        {
            updateTimer.Interval = 6 * 60 * 60 * 1000;   // danach alle 6 Stunden
            await UpdateAsync(manual: false);
        };
        updateTimer.Start();
        UpdateUi();
        _ = TickAsync();
        if (Program.JustUpdated) Tip(6000, AppName, $"BRO AI Connect wurde auf {Version} aktualisiert.", ToolTipIcon.Info);
    }

    // ---------- regelmaessig: BRO suchen und Zustand melden ----------

    async Task TickAsync()
    {
        if (busy || sleeping || updating || status == Status.Pairing) return;
        busy = true;
        try
        {
            if (status != Status.Connected && status != Status.NotPaired) { status = Status.Searching; UpdateUi(); }

            if (string.IsNullOrEmpty(bro.Ip) || status != Status.Connected)
            {
                if (!await bro.FindAsync(settings)) { status = Status.NotFound; UpdateUi(); return; }
            }

            string token = settings.GetToken();
            if (token == "")
            {
                await ReadInfoAsync();
                status = Status.NotPaired;
                UpdateUi();
                if (!pairOfferShown)
                {
                    pairOfferShown = true;
                    Tip(8000, "BRO AI 2 gefunden",
                        "Hier klicken zum Koppeln (oder Rechtsklick auf das Symbol > Mit BRO koppeln).", ToolTipIcon.Info, Balloon.Pair);
                }
                return;
            }

            await SendModeAsync(CurrentMode(), force: true);
        }
        finally { busy = false; }
    }

    async Task ReadInfoAsync()
    {
        var info = await bro.GetAsync("/api/info");
        if (info.Ok)
        {
            broVersion = info.Str("version");
            broOta = info.Json.TryGetProperty("ota", out var o) && o.ValueKind == System.Text.Json.JsonValueKind.True;
        }
    }

    string CurrentMode()
    {
        if (locked) return "idle";
        return IdleTime().TotalMinutes >= settings.IdleMinutes ? "idle" : "active";
    }

    async Task SendModeAsync(string mode, bool force = false)
    {
        string token = settings.GetToken();
        if (token == "" || string.IsNullOrEmpty(bro.Ip)) return;
        if (!force && mode == lastMode) return;

        var a = await bro.GetAsync($"/api/state?mode={mode}&token={BroClient.Q(token)}");
        if (a.Ok)
        {
            lastMode = mode;
            if (status != Status.Connected) { status = Status.Connected; await ReadInfoAsync(); }
        }
        else if (a.Code == 403)
        {
            // BRO kennt den Schluessel nicht mehr (z. B. am Display entkoppelt)
            settings.SetToken("");
            status = Status.NotPaired;
            pairOfferShown = true;
            Tip(8000, AppName, "BRO hat die Kopplung aufgehoben. Rechtsklick > Mit BRO koppeln.", ToolTipIcon.Warning);
        }
        else
        {
            status = Status.NotFound;   // beim naechsten Mal wird neu gesucht
        }
        UpdateUi();
    }

    // ---------- Koppeln ----------

    async Task PairAsync()
    {
        if (status == Status.Pairing) return;
        if (string.IsNullOrEmpty(bro.Ip) && !await bro.FindAsync(settings))
        {
            MessageBox.Show("BRO AI 2 wurde nicht gefunden.\n\nIst er an und im selben WLAN? Sonst unter \"BRO-Adresse ändern...\" die IP-Adresse eintragen (steht auf BRO unter Einstellungen).",
                AppName, MessageBoxButtons.OK, MessageBoxIcon.Information);
            return;
        }

        string nonce = Guid.NewGuid().ToString("N")[..12];
        var start = await bro.GetAsync($"/api/pair?name={BroClient.Q(Environment.MachineName)}&nonce={nonce}");
        if (start.Code == 409)
        {
            MessageBox.Show("BRO fragt gerade schon wegen einer anderen Kopplung. Bitte gleich nochmal versuchen.", AppName);
            return;
        }
        if (start.Code != 202)
        {
            MessageBox.Show("BRO antwortet nicht. Bitte nochmal versuchen.", AppName);
            return;
        }

        status = Status.Pairing;
        UpdateUi();
        Tip(10000, "Koppeln", "Bitte auf BRO \"Ja\" tippen.", ToolTipIcon.Info);

        for (int i = 0; i < 65; i++)
        {
            await Task.Delay(1000);
            var s = await bro.GetAsync($"/api/pair/status?nonce={nonce}");
            string state = s.Str("state");
            if (state == "accepted")
            {
                settings.SetToken(s.Str("token"));
                status = Status.Connected;
                lastMode = "";
                await ReadInfoAsync();
                await SendModeAsync("active", force: true);
                Tip(5000, AppName, "Gekoppelt! BRO AI 2 ist jetzt mit diesem Laptop verbunden.", ToolTipIcon.Info);
                UpdateUi();
                return;
            }
            if (state == "denied" || state == "none") break;
        }
        status = Status.NotPaired;
        UpdateUi();
        Tip(5000, AppName, "Nicht gekoppelt.", ToolTipIcon.Warning);
    }

    async Task UnpairAsync()
    {
        if (MessageBox.Show("Diesen Laptop von BRO AI 2 entkoppeln?", AppName, MessageBoxButtons.YesNo) != DialogResult.Yes) return;
        string token = settings.GetToken();
        if (token != "") await bro.GetAsync($"/api/unpair?token={BroClient.Q(token)}");
        settings.SetToken("");
        status = Status.NotPaired;
        pairOfferShown = true;
        UpdateUi();
    }

    void Tip(int ms, string title, string text, ToolTipIcon icon, Balloon kind = Balloon.None)
    {
        balloon = kind;
        tray.ShowBalloonTip(ms, title, text, icon);
    }

    // ---------- Updates (BRO-Firmware und dieses Programm) ----------

    async Task UpdateAsync(bool manual)
    {
        if (updating) return;
        var r = await Updater.CheckAsync();
        if (r == null)
        {
            if (manual) MessageBox.Show("Konnte nicht nach Updates suchen. Ist das Internet da?", AppName);
            return;
        }

        bool broKnown = status == Status.Connected && broVersion != "";
        bool connectNew = r.ConnectZipUrl != "" && Updater.Newer(r.Connect, Version);
        bool broNew = broKnown && r.Bro2BinUrl != "" && Updater.Newer(r.Bro2, broVersion);

        if (!connectNew && !broNew)
        {
            if (manual)
                MessageBox.Show("Alles aktuell.\n\n" +
                    $"BRO AI Connect {Version}\n" +
                    (broKnown ? $"BRO AI 2 v{broVersion}" : "BRO AI 2: gerade nicht verbunden"), AppName);
            return;
        }

        string list = (broNew ? $"• BRO AI 2: v{broVersion} → v{r.Bro2}\n" : "") +
                      (connectNew ? $"• BRO AI Connect: {Version} → {r.Connect}\n" : "");

        if (!manual)
        {
            string key = r.Connect + "/" + r.Bro2;   // jede neue Version nur einmal melden
            if (key == notifiedUpdate) return;
            notifiedUpdate = key;
            Tip(15000, "Update verfügbar", list + "Hier klicken zum Installieren.", ToolTipIcon.Info, Balloon.Update);
            return;
        }

        string notes = string.IsNullOrWhiteSpace(r.Notes) ? "" : "\nNeu:\n" + (r.Notes.Length > 600 ? r.Notes[..600] + " ..." : r.Notes) + "\n";
        if (MessageBox.Show($"Neue Version verfügbar:\n\n{list}{notes}\nJetzt installieren?" +
                (broNew ? "\n\nBRO zeigt dabei einen Fortschrittsbalken und startet danach neu. Nicht ausschalten!" : ""),
                AppName, MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;

        updating = true;
        try
        {
            if (broNew)
            {
                if (!broOta)
                {
                    MessageBox.Show($"BRO AI 2 v{broVersion} kann noch keine Updates übers WLAN.\n" +
                        "Bitte einmal v0.6 oder neuer per USB-Kabel aufspielen, danach geht es übers WLAN.", AppName);
                }
                else
                {
                    Tip(5000, AppName, $"BRO AI 2 v{r.Bro2} wird geladen und installiert ...", ToolTipIcon.Info);
                    var bin = await Updater.DownloadAsync(r.Bro2BinUrl);
                    string err = await Updater.SendFirmwareAsync(bro.Ip, settings.GetToken(), bin);
                    if (err != "")
                    {
                        MessageBox.Show("Das BRO-Update hat nicht geklappt.\n\n" + err +
                            "\n\nBRO läuft mit der alten Version weiter.", AppName);
                    }
                    else
                    {
                        // warten, bis BRO neu gestartet ist
                        bool back = false;
                        for (int i = 0; i < 30 && !back; i++)
                        {
                            await Task.Delay(2000);
                            var info = await bro.GetAsync("/api/info");
                            back = info.Ok && info.Str("version") == r.Bro2;
                        }
                        if (back) broVersion = r.Bro2;
                        lastMode = "";
                        Tip(6000, AppName, back ? $"BRO AI 2 ist jetzt auf v{r.Bro2}." : "BRO startet neu und ist gleich wieder da.", ToolTipIcon.Info);
                    }
                }
            }

            if (connectNew)
            {
                var zip = await Updater.DownloadAsync(r.ConnectZipUrl);
                string err = Updater.ReplaceSelf(zip);
                if (err == "") { ExitApp(); return; }   // die neue Version startet von selbst
                MessageBox.Show("BRO AI Connect konnte sich nicht aktualisieren.\n\n" + err, AppName);
            }
        }
        catch (Exception e)
        {
            MessageBox.Show("Update fehlgeschlagen: " + e.Message, AppName);
        }
        finally
        {
            updating = false;
            UpdateUi();
        }
    }

    // ---------- weitere Menuepunkte ----------

    async Task SayAsync()
    {
        string text = InputDialog.Ask(AppName, "Text für BROs Sprechblase (bis 60 Zeichen):", "", 60);
        if (string.IsNullOrWhiteSpace(text)) return;
        var a = await bro.GetAsync($"/api/say?text={BroClient.Q(text)}&token={BroClient.Q(settings.GetToken())}");
        if (!a.Ok) MessageBox.Show("Hat nicht geklappt. Ist BRO verbunden?", AppName);
    }

    void OpenTestPage()
    {
        string target = !string.IsNullOrEmpty(bro.Ip) ? bro.Ip : settings.Host;
        try { Process.Start(new ProcessStartInfo($"http://{target}/") { UseShellExecute = true }); } catch { }
    }

    async Task ChangeAddressAsync()
    {
        string text = InputDialog.Ask(AppName,
            "Name oder IP-Adresse von BRO AI 2\n(Standard: bro-ai-2.local, die IP steht auf BRO unter Einstellungen):",
            settings.Host, 64);
        if (text == null) return;
        settings.Host = string.IsNullOrWhiteSpace(text) ? "bro-ai-2.local" : text.Trim();
        settings.Save();
        status = Status.Searching;
        UpdateUi();
        await TickAsync();
    }

    void ShowStatusBalloon()
    {
        Tip(4000, AppName, StatusText() + (status == Status.NotPaired ? "\nHier klicken zum Koppeln." : ""), ToolTipIcon.None,
            status == Status.NotPaired ? Balloon.Pair : Balloon.None);
    }

    // ---------- Windows-Ereignisse ----------

    void OnSessionSwitch(object sender, SessionSwitchEventArgs e)
    {
        if (e.Reason == SessionSwitchReason.SessionLock) { locked = true; _ = SendModeAsync("idle"); }
        if (e.Reason == SessionSwitchReason.SessionUnlock) { locked = false; _ = SendModeAsync("active"); }
    }

    void OnPowerModeChanged(object sender, PowerModeChangedEventArgs e)
    {
        if (e.Mode == PowerModes.Suspend)
        {
            sleeping = true;
            bro.SendBlocking($"/api/state?mode=shutdown&token={BroClient.Q(settings.GetToken())}", 2000);
            lastMode = "shutdown";
        }
        else if (e.Mode == PowerModes.Resume)
        {
            sleeping = false;
            lastMode = "";
            // WLAN braucht nach dem Aufwachen ein paar Sekunden
            _ = Task.Delay(5000).ContinueWith(_ => TickAsync(), TaskScheduler.FromCurrentSynchronizationContext());
        }
    }

    void OnSessionEnding(object sender, SessionEndingEventArgs e)
    {
        // Laptop wird heruntergefahren oder abgemeldet: BRO schlafen schicken
        bro.SendBlocking($"/api/state?mode=shutdown&token={BroClient.Q(settings.GetToken())}", 2000);
    }

    // ---------- Anzeige ----------

    string StatusText() => status switch
    {
        Status.Connected => "BRO AI 2: verbunden ✓" + (broVersion != "" ? $" (v{broVersion})" : ""),
        Status.NotPaired => "BRO AI 2 gefunden, nicht gekoppelt",
        Status.Pairing => "Warte auf \"Ja\" an BRO ...",
        Status.NotFound => "BRO AI 2 nicht erreichbar",
        _ => "Suche BRO AI 2 ...",
    };

    void UpdateUi()
    {
        miStatus.Text = StatusText() + $"  ·  Connect {Version}";
        bool paired = settings.GetToken() != "";
        miPair.Visible = !paired;
        miPair.Enabled = status != Status.Pairing;
        miUnpair.Visible = paired;
        miSay.Enabled = status == Status.Connected;
        tray.Icon = status == Status.Connected ? iconOn : iconOff;
        string tip = $"{AppName} {Version}\n{StatusText()}";
        tray.Text = tip.Length > 63 ? tip[..63] : tip;   // Windows erlaubt hier nur 63 Zeichen
    }

    // ---------- Autostart ----------

    static bool IsAutostart()
    {
        using var k = Registry.CurrentUser.OpenSubKey(RunKey);
        return k?.GetValue(AppName) != null;
    }

    static void SetAutostart(bool on)
    {
        using var k = Registry.CurrentUser.CreateSubKey(RunKey);
        if (on) k.SetValue(AppName, $"\"{Environment.ProcessPath}\"");
        else k.DeleteValue(AppName, false);
    }

    void ExitApp()
    {
        timer.Stop();
        updateTimer.Stop();
        SystemEvents.SessionSwitch -= OnSessionSwitch;
        SystemEvents.PowerModeChanged -= OnPowerModeChanged;
        SystemEvents.SessionEnding -= OnSessionEnding;
        tray.Visible = false;
        tray.Dispose();
        ExitThread();
    }

    // ---------- Leerlauf: wie lange keine Maus/Tastatur? ----------

    [StructLayout(LayoutKind.Sequential)]
    struct LASTINPUTINFO { public uint cbSize; public uint dwTime; }

    [DllImport("user32.dll")]
    static extern bool GetLastInputInfo(ref LASTINPUTINFO plii);

    static TimeSpan IdleTime()
    {
        var info = new LASTINPUTINFO { cbSize = (uint)Marshal.SizeOf<LASTINPUTINFO>() };
        if (!GetLastInputInfo(ref info)) return TimeSpan.Zero;
        return TimeSpan.FromMilliseconds(unchecked((uint)Environment.TickCount - info.dwTime));
    }
}
