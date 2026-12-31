using System.Diagnostics;
using System.Runtime.InteropServices;
using Microsoft.Win32;

namespace BroAiConnect;

// Das Symbol unten rechts mit Menue und die ganze Logik
public class TrayApp : ApplicationContext
{
    const string AppName = "BRO AI Connect";
    public const string Version = "0.5.2";
    const string RunKey = @"Software\Microsoft\Windows\CurrentVersion\Run";

    enum Status { Searching, NotFound, NotPaired, Pairing, Connected }
    enum Balloon { None, Pair, Update }

    readonly Settings settings = Settings.Load();
    readonly BroClient bro = new();
    readonly StickClient stick = new();
    readonly WorkTimer work = new();
    readonly PcStats pc = new();
    readonly System.Windows.Forms.Timer stepTimer = new() { Interval = 1000 };   // Smart Work Timer: jede Sekunde
    readonly Stopwatch stepWatch = Stopwatch.StartNew();
    readonly NotifyIcon tray = new();
    readonly System.Windows.Forms.Timer timer = new() { Interval = 30000 };   // alle 30 s melden
    readonly System.Windows.Forms.Timer updateTimer = new() { Interval = 60000 };   // erste Update-Suche nach 1 Minute

    readonly ToolStripMenuItem miTitle = new() { Enabled = false };   // 0.5.2: Überschrift ganz oben
    readonly ToolStripMenuItem miStatus = new() { Enabled = false };
    readonly ToolStripMenuItem miStickStatus = new() { Enabled = false };
    readonly ToolStripMenuItem miWork = new() { Enabled = false };
    readonly ToolStripMenuItem miStick = new("Adresse von BRO AI ändern...");
    readonly ToolStripMenuItem miStickPair = new("BRO AI suchen und koppeln...");
    readonly ToolStripMenuItem miStickUnpair = new("BRO AI entkoppeln");
    readonly ToolStripMenuItem miLog = new("Protokoll öffnen");
    readonly ToolStripMenuItem miPair = new("BRO AI 2 koppeln...");
    readonly ToolStripMenuItem miUnpair = new("BRO AI 2 entkoppeln");
    readonly ToolStripMenuItem miSay = new("Text an die BROs senden...");
    readonly ToolStripMenuItem miWeb = new("Testseite von BRO AI 2 öffnen");
    readonly ToolStripMenuItem miAddress = new("Adresse von BRO AI 2 ändern...");
    readonly ToolStripMenuItem miUpdate = new("Nach Updates suchen...");
    readonly ToolStripMenuItem miAutostart = new("Mit Windows starten") { CheckOnClick = true };
    readonly ToolStripMenuItem miExit = new("Beenden");

    readonly Icon iconOn = Icons.Make(true), iconOff = Icons.Make(false);

    Status status = Status.Searching;
    string broVersion = "";
    string lastMode = "";
    bool locked = false, sleeping = false, busy = false, pairOfferShown = false;
    bool broOta = false, broSmart = false, updating = false, stepBusy = false, shuttingDown = false;
    bool stickBusy = false, stickPairing = false;
    bool broPcInfo = false, pcBusy = false, pcFast = false;   // 0.5: PC-Info fuer BRO AI 2 (ab Firmware 2.0)
    int pcCount = 0;
    string lastState = "", stickLast = "";
    DateTime stickBeat = DateTime.MinValue;
    string notifiedUpdate = "";
    Balloon balloon = Balloon.None;

    public TrayApp()
    {
        SynchronizationContext.SetSynchronizationContext(new WindowsFormsSynchronizationContext());

        var menu = new ContextMenuStrip();
        miTitle.Font = new Font(menu.Font, FontStyle.Bold);
        menu.Items.AddRange(new ToolStripItem[] {
            miTitle, new ToolStripSeparator(),
            miStickStatus, miStatus, miWork, new ToolStripSeparator(),
            miPair, miUnpair, miWeb, miAddress, new ToolStripSeparator(),
            miStickPair, miStickUnpair, miStick, new ToolStripSeparator(),
            miSay, new ToolStripSeparator(),
            miUpdate, miLog, new ToolStripSeparator(),
            miAutostart, miExit });
        miPair.Click += async (_, _) => await PairAsync();
        miUnpair.Click += async (_, _) => await UnpairAsync();
        miSay.Click += async (_, _) => await SayAsync();
        miWeb.Click += (_, _) => OpenTestPage();
        miAddress.Click += async (_, _) => await ChangeAddressAsync();
        miStick.Click += async (_, _) => await ChangeStickAsync();
        miStickPair.Click += async (_, _) => await PairStickAsync();
        miStickUnpair.Click += async (_, _) => await UnpairStickAsync();
        miLog.Click += (_, _) => { try { Process.Start(new ProcessStartInfo(Log.FilePath) { UseShellExecute = true }); } catch { } };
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

        // moeglichst frueh vom Herunterfahren erfahren (dann ist das WLAN noch da)
        try { SetProcessShutdownParameters(0x3FF, 0); } catch { }

        stick.Host = settings.StickHost = InputDialog.CleanHost(settings.StickHost);
        stick.Token = settings.GetStickToken();
        Log.Write("================================");
        Log.Write($"BRO AI Connect {Version} gestartet. Suchen nach {settings.LookMinutes} min, schlafen nach {settings.SleepMinutes} min, " +
                  $"Pause-Erinnerung nach {settings.WorkLimitMinutes} min" + (stick.Enabled ? ", kleiner BRO wird gesteuert." : "."));

        timer.Tick += async (_, _) => { await TickAsync(); await StickTickAsync(); };
        timer.Start();
        stepTimer.Tick += async (_, _) => await StepAsync();
        stepTimer.Start();
        updateTimer.Tick += async (_, _) =>
        {
            updateTimer.Interval = 6 * 60 * 60 * 1000;   // danach alle 6 Stunden
            await UpdateAsync(manual: false);
        };
        updateTimer.Start();
        UpdateUi();
        _ = TickAsync();
        _ = StickTickAsync();
        if (Program.JustUpdated) Tip(6000, AppName, $"BRO AI Connect wurde auf v{Version} aktualisiert.", ToolTipIcon.Info);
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
            broSmart = info.Json.TryGetProperty("smart", out var sm) && sm.ValueKind == System.Text.Json.JsonValueKind.True;
            broPcInfo = info.Json.TryGetProperty("pcinfo", out var pi) && pi.ValueKind == System.Text.Json.JsonValueKind.True;
        }
    }

    // Zustand des Smart Work Timers -> Befehl fuer BRO AI 2
    // (aeltere BRO-AI-2-Versionen kennen nur active / idle)
    string CurrentMode()
    {
        if (broSmart)
            return work.State switch { "idle" => "sleep", "work" => "active", _ => work.State };
        return work.State == "idle" ? "idle" : "active";
    }


    static string StateName(string state) => state switch
    {
        "idle" => "schläft (Pause)", "look" => "sucht dich", "break" => "Da bist du ja wieder!",
        "angry" => "Pause-Erinnerung!", _ => "wach",
    };

    // ---------- Smart Work Timer: jede Sekunde ----------

    async Task StepAsync()
    {
        double elapsed = stepWatch.Elapsed.TotalSeconds;
        stepWatch.Restart();
        if (stepBusy || shuttingDown || sleeping || updating) return;
        stepBusy = true;
        try
        {
            // lief eine Runde viel laenger, war der Laptop eingefroren (Standby / Deckel zu)
            if (elapsed > 10)
            {
                Log.Write($"Programm war {(int)elapsed} s eingefroren (Standby/Deckel zu?).");
                elapsed = 0;   // zaehlt nicht als Arbeitszeit
                lastMode = "";
                stickLast = "";
            }

            string note = work.Step(IdleTime().TotalSeconds, elapsed, locked, settings);
            if (note != null) Log.Write(note);
            if (work.State != lastState)
            {
                lastState = work.State;
                Log.Write("-> " + StateName(work.State));
            }

            // BRO AI 2 (nur bei Aenderung, das Lebenszeichen kommt alle 30 s aus TickAsync)
            if (status == Status.Connected) await SendModeAsync(CurrentMode());

            // 0.5: PC-Info: alle 2 s, solange BRO die App zeigt, sonst alle 10 s
            if (status == Status.Connected && broPcInfo && !locked && !pcBusy && ++pcCount >= (pcFast ? 2 : 10))
            {
                pcCount = 0;
                _ = SendPcAsync();
            }

            // kleiner BRO (BRO AI)
            if (stick.Enabled && stick.Ip != "")
            {
                string st = work.State;
                if (st != stickLast)
                {
                    if (await stick.SendAsync(st)) { stickLast = st; stickBeat = DateTime.Now; }
                }
                else if ((DateTime.Now - stickBeat).TotalSeconds >= 30)
                {
                    // Lebenszeichen fuer die ONLINE-Anzeige (wie bro_ai.py: nach "break" einfach "work")
                    stickBeat = DateTime.Now;
                    await stick.SendAsync(st == "break" ? "work" : st);
                }
                CheckStickToken();
            }
            UpdateUi();
        }
        catch (Exception e) { Log.Write("Fehler: " + e.Message); }
        finally { stepBusy = false; }
    }

    async Task SendPcAsync()
    {
        pcBusy = true;
        try
        {
            string token = settings.GetToken();
            if (token == "" || string.IsNullOrEmpty(bro.Ip)) return;
            var a = await bro.GetAsync($"/api/pc?token={BroClient.Q(token)}{pc.Query()}");
            pcFast = a.Ok && a.Json.ValueKind == System.Text.Json.JsonValueKind.Object &&
                     a.Json.TryGetProperty("fast", out var f) && f.ValueKind == System.Text.Json.JsonValueKind.True;
        }
        catch { pcFast = false; }
        finally { pcBusy = false; }
    }

    async Task SendModeAsync(string mode, bool force = false)
    {
        string token = settings.GetToken();
        if (token == "" || string.IsNullOrEmpty(bro.Ip)) return;
        if (!force && mode == lastMode) return;

        string extra = broSmart ? $"&work={work.WorkMinutes}&limit={settings.WorkLimitMinutes}" : "";
        var a = await bro.GetAsync($"/api/state?mode={mode}&token={BroClient.Q(token)}{extra}");
        if (a.Ok)
        {
            lastMode = mode;
            if (status != Status.Connected) { status = Status.Connected; await ReadInfoAsync(); Log.Write("Verbindung zu BRO AI 2 ist da."); }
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
            if (status == Status.Connected) Log.Write("Keine Verbindung zu BRO AI 2.");
            status = Status.NotFound;   // beim naechsten Mal wird neu gesucht
        }
        UpdateUi();
    }

    // ---------- BRO AI (klein): suchen, koppeln ----------

    // alle 30 s: nicht erreichbar? Dann neu suchen (Name im Netz oder letzte IP)
    async Task StickTickAsync()
    {
        if (!stick.Enabled || stickBusy || stickPairing || sleeping || updating || shuttingDown) return;
        if (stick.Ip != "" && stick.Online == true) return;
        stickBusy = true;
        try
        {
            if (await stick.FindAsync(settings))
            {
                stickLast = "";   // Zustand gleich neu schicken
                Log.Write($"BRO AI gefunden: {stick.Ip}, Firmware {stick.Version}" + (stick.Smart ? (stick.UseApi ? ", gekoppelt." : ", nicht gekoppelt.") : " (alte Befehle)."));
            }
            UpdateUi();
        }
        finally { stickBusy = false; }
    }

    void CheckStickToken()
    {
        if (!stick.TokenRejected) return;
        stick.TokenRejected = false;
        settings.SetStickToken("");
        stickLast = "";
        Log.Write("BRO AI kennt den Schlüssel nicht mehr (am Stick entkoppelt).");
        Tip(8000, AppName, "BRO AI hat die Kopplung aufgehoben. Rechtsklick > BRO AI suchen und koppeln.", ToolTipIcon.Warning);
        UpdateUi();
    }

    async Task PairStickAsync(string ip = null)
    {
        if (stickPairing) return;
        stickPairing = true;
        try
        {
            string host = "";
            if (ip == null)
            {
                Tip(5000, AppName, "Suche BRO AI im WLAN ... (dauert ein paar Sekunden)", ToolTipIcon.Info);
                var list = await Discovery.FindBroAisAsync();
                if (list.Count == 0)
                {
                    InputDialog.Message("Kein BRO AI gefunden.\n\nIst er an und im selben WLAN?\n" +
                        "Hat er schon Firmware 13.0? (Ältere Firmware: \"Adresse von BRO AI ändern...\" benutzen.)",
                        AppName, MessageBoxButtons.OK, MessageBoxIcon.Information);
                    return;
                }
                int pick = 0;
                if (list.Count > 1)
                {
                    pick = InputDialog.Choose(AppName, "Mehrere BRO AI gefunden. Welcher gehört zu diesem Laptop?\n" +
                        "(Den Namen zeigt BRO AI unter Menü > Einstellungen > Verbindung.)", list.Select(f => f.ToString()).ToArray());
                    if (pick < 0) return;
                }
                ip = list[pick].Ip;
                host = list[pick].Host;
            }

            using var http = new HttpClient(new HttpClientHandler { UseProxy = false }) { Timeout = TimeSpan.FromSeconds(4) };
            async Task<(int code, string body)> Get(string path)
            {
                try { using var r = await http.GetAsync($"http://{ip}{path}"); return ((int)r.StatusCode, await r.Content.ReadAsStringAsync()); }
                catch { return (0, ""); }
            }
            string J(string body, string key)
            {
                try { return StickClient.Str(System.Text.Json.JsonDocument.Parse(body).RootElement, key); } catch { return ""; }
            }

            var info = await Get("/api/info");
            if (info.code != 200 || J(info.body, "name") != "BRO AI")
            {
                InputDialog.Message("Dieser BRO AI kann noch nicht koppeln (Firmware älter als 13.0).\n" +
                    "Er wird trotzdem mit den alten Befehlen gesteuert.", AppName);
                return;
            }
            if (host == "") host = J(info.body, "host");

            string nonce = Guid.NewGuid().ToString("N")[..12];
            var start = await Get($"/api/pair?name={BroClient.Q(Environment.MachineName)}&nonce={nonce}");
            if (start.code == 409) { InputDialog.Message("BRO AI fragt gerade schon etwas anderes. Bitte gleich nochmal versuchen.", AppName); return; }
            if (start.code != 202) { InputDialog.Message("BRO AI antwortet nicht. Bitte nochmal versuchen.", AppName); return; }

            Tip(10000, "BRO AI koppeln", "Bitte an BRO AI die M5-Taste drücken (Ja).", ToolTipIcon.Info);
            for (int i = 0; i < 65; i++)
            {
                await Task.Delay(1000);
                var st = await Get($"/api/pair/status?nonce={nonce}");
                string state = J(st.body, "state");
                if (state == "accepted")
                {
                    string token = J(st.body, "token");
                    settings.StickHost = host != "" ? host + ".local" : ip;
                    settings.StickLastIp = ip;
                    settings.SetStickToken(token);   // speichert auch die anderen Werte
                    stick.Host = settings.StickHost;
                    stick.Token = token;
                    stick.SetFound(ip, J(info.body, "version"));
                    stickLast = "";
                    Log.Write($"BRO AI gekoppelt ({settings.StickHost}, {ip}).");
                    Tip(6000, AppName, "Gekoppelt! BRO AI ist jetzt mit diesem Laptop verbunden.\n" +
                        "Falls bro_ai.py noch läuft: Aufgabe \"BRO AI Hintergrundstart\" deaktivieren.", ToolTipIcon.Info);
                    UpdateUi();
                    return;
                }
                if (state == "denied" || state == "none") break;
            }
            Tip(5000, AppName, "BRO AI wurde nicht gekoppelt.", ToolTipIcon.Warning);
        }
        finally { stickPairing = false; UpdateUi(); }
    }

    async Task UnpairStickAsync()
    {
        if (InputDialog.Message("Diesen Laptop von BRO AI entkoppeln?", AppName, MessageBoxButtons.YesNo) != DialogResult.Yes) return;
        await stick.UnpairAsync();
        settings.SetStickToken("");
        stickLast = "";
        Log.Write("BRO AI entkoppelt.");
        UpdateUi();
    }

    // ---------- Koppeln ----------

    async Task PairAsync()
    {
        if (status == Status.Pairing) return;
        if (string.IsNullOrEmpty(bro.Ip) && !await bro.FindAsync(settings))
        {
            InputDialog.Message("BRO AI 2 wurde nicht gefunden.\n\nIst er an und im selben WLAN? Sonst unter \"Adresse von BRO AI 2 ändern...\" die IP-Adresse eintragen (steht auf BRO unter Einstellungen).",
                AppName, MessageBoxButtons.OK, MessageBoxIcon.Information);
            return;
        }

        string nonce = Guid.NewGuid().ToString("N")[..12];
        var start = await bro.GetAsync($"/api/pair?name={BroClient.Q(Environment.MachineName)}&nonce={nonce}");
        if (start.Code == 409)
        {
            InputDialog.Message("BRO fragt gerade schon wegen einer anderen Kopplung. Bitte gleich nochmal versuchen.", AppName);
            return;
        }
        if (start.Code != 202)
        {
            InputDialog.Message("BRO antwortet nicht. Bitte nochmal versuchen.", AppName);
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
        if (InputDialog.Message("Diesen Laptop von BRO AI 2 entkoppeln?", AppName, MessageBoxButtons.YesNo) != DialogResult.Yes) return;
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
            if (manual) InputDialog.Message("Konnte nicht nach Updates suchen. Ist das Internet da?", AppName);
            return;
        }

        bool broKnown = status == Status.Connected && broVersion != "";
        bool connectNew = r.ConnectZipUrl != "" && Updater.Newer(r.Connect, Version);
        bool broNew = broKnown && r.Bro2BinUrl != "" && Updater.Newer(r.Bro2, broVersion);
        bool stickKnown = stick.Enabled && stick.Online == true && stick.Version != "";
        bool stickNew = stickKnown && stick.UseApi && stick.Ota && r.BroAiBinUrl != "" && Updater.Newer(r.BroAi, stick.Version);
        bool stickCable = stickKnown && !stick.Smart && r.BroAi != "" && Updater.Newer(r.BroAi, stick.Version);   // alte Firmware: nur per Kabel

        if (!connectNew && !broNew && !stickNew)
        {
            if (manual)
                InputDialog.Message("Alles aktuell.\n\n" +
                    $"BRO AI Connect v{Version}\n" +
                    (broKnown ? $"BRO AI 2 v{broVersion}" : "BRO AI 2: gerade nicht verbunden") + "\n" +
                    (!stick.Enabled ? "BRO AI: nicht eingerichtet" : stickKnown ? $"BRO AI v{stick.Version}" : "BRO AI: gerade nicht verbunden") +
                    (stickCable ? $"\n\nFür BRO AI gibt es v{r.BroAi}. Das muss einmal per USB-Kabel aufgespielt werden, danach geht es übers WLAN." : ""),
                    AppName);
            return;
        }

        string list = (broNew ? $"• BRO AI 2: v{broVersion} → v{r.Bro2}\n" : "") +
                      (stickNew ? $"• BRO AI: v{stick.Version} → v{r.BroAi}\n" : "") +
                      (connectNew ? $"• BRO AI Connect: v{Version} → v{r.Connect}\n" : "");

        if (!manual)
        {
            string key = r.Connect + "/" + r.Bro2 + "/" + r.BroAi;   // jede neue Version nur einmal melden
            if (key == notifiedUpdate) return;
            notifiedUpdate = key;
            Tip(15000, "Update verfügbar", list + "Hier klicken zum Installieren.", ToolTipIcon.Info, Balloon.Update);
            return;
        }

        string notes = string.IsNullOrWhiteSpace(r.Notes) ? "" : "\nNeu:\n" + (r.Notes.Length > 600 ? r.Notes[..600] + " ..." : r.Notes) + "\n";
        if (InputDialog.Message($"Neue Version verfügbar:\n\n{list}{notes}\nJetzt installieren?" +
                (broNew || stickNew ? "\n\nBRO zeigt dabei einen Fortschrittsbalken und startet danach neu. Nicht ausschalten!" : ""),
                AppName, MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;

        updating = true;
        try
        {
            if (broNew)
            {
                if (!broOta)
                {
                    InputDialog.Message($"BRO AI 2 v{broVersion} kann noch keine Updates übers WLAN.\n" +
                        "Bitte einmal v0.6 oder neuer per USB-Kabel aufspielen, danach geht es übers WLAN.", AppName);
                }
                else
                {
                    Tip(5000, AppName, $"BRO AI 2 v{r.Bro2} wird geladen und installiert ...", ToolTipIcon.Info);
                    var bin = await Updater.DownloadAsync(r.Bro2BinUrl);
                    string err = await Updater.SendFirmwareAsync(bro.Ip, settings.GetToken(), bin);
                    if (err != "")
                    {
                        InputDialog.Message("Das BRO-Update hat nicht geklappt.\n\n" + err +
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
                        if (back) { broVersion = r.Bro2; await ReadInfoAsync(); }
                        lastMode = "";
                        Tip(6000, AppName, back ? $"BRO AI 2 ist jetzt auf v{r.Bro2}." : "BRO startet neu und ist gleich wieder da.", ToolTipIcon.Info);
                    }
                }
            }

            if (stickNew)
            {
                Tip(5000, AppName, $"BRO AI {r.BroAi} wird geladen und installiert ...", ToolTipIcon.Info);
                var bin = await Updater.DownloadAsync(r.BroAiBinUrl);
                string err = await Updater.SendFirmwareAsync(stick.Ip, stick.Token, bin, "BRO_AI.bin");
                if (err != "")
                {
                    InputDialog.Message("Das Update von BRO AI hat nicht geklappt.\n\n" + err +
                        "\n\nBRO AI läuft mit der alten Version weiter.", AppName);
                }
                else
                {
                    bool back = false;
                    for (int i = 0; i < 30 && !back; i++)
                    {
                        await Task.Delay(2000);
                        back = await stick.InfoVersionAsync() == r.BroAi;
                    }
                    stick.Reset();
                    stickLast = "";
                    await StickTickAsync();
                    Log.Write(back ? $"BRO AI auf {r.BroAi} aktualisiert." : "BRO AI startet nach dem Update neu.");
                    Tip(6000, AppName, back ? $"BRO AI ist jetzt auf {r.BroAi}." : "BRO AI startet neu und ist gleich wieder da.", ToolTipIcon.Info);
                }
            }

            if (connectNew)
            {
                var zip = await Updater.DownloadAsync(r.ConnectZipUrl);
                string err = Updater.ReplaceSelf(zip);
                if (err == "") { ExitApp(); return; }   // die neue Version startet von selbst
                InputDialog.Message("BRO AI Connect konnte sich nicht aktualisieren.\n\n" + err, AppName);
            }
        }
        catch (Exception e)
        {
            InputDialog.Message("Update fehlgeschlagen: " + e.Message, AppName);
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
        string text = InputDialog.Ask(AppName, "Text für die Sprechblase (BRO AI 2 bis 60 Zeichen, BRO AI bis 31):", "", 60);
        if (string.IsNullOrWhiteSpace(text)) return;
        bool any = false;
        if (status == Status.Connected)
            any |= (await bro.GetAsync($"/api/say?text={BroClient.Q(text)}&token={BroClient.Q(settings.GetToken())}")).Ok;
        if (stick.UseApi) any |= await stick.SayAsync(text);
        if (!any) InputDialog.Message("Hat nicht geklappt. Ist ein BRO verbunden? (BRO AI braucht dafür Firmware 13.0 und Kopplung.)", AppName);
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
        settings.Host = string.IsNullOrWhiteSpace(text) ? "bro-ai-2.local" : InputDialog.CleanHost(text);
        settings.Save();
        status = Status.Searching;
        UpdateUi();
        await TickAsync();
    }

    async Task ChangeStickAsync()
    {
        string text = InputDialog.Ask(AppName,
            "IP-Adresse von BRO AI.\n" +
            "Steht in bro_ai.py bei ROBOT_IP. Leer lassen = kleinen BRO nicht steuern.",
            settings.StickHost, 64);
        if (text == null) return;
        string newHost = InputDialog.CleanHost(text);
        if (newHost != settings.StickHost) { settings.StickLastIp = ""; settings.SetStickToken(""); stick.Token = ""; }
        settings.StickHost = newHost;
        settings.Save();
        stick.Host = settings.StickHost;
        stick.Reset();
        stickLast = "";
        UpdateUi();
        if (!stick.Enabled) { Log.Write("Kleiner BRO wird nicht mehr gesteuert."); return; }

        Log.Write("BRO AI eingerichtet: " + settings.StickHost);
        stick.Reset();
        bool ok = await stick.FindAsync(settings) && await stick.SendAsync(work.State);
        if (ok) stickLast = work.State;
        UpdateUi();
        if (ok && stick.Smart && !stick.UseApi &&
            InputDialog.Message($"BRO AI (Firmware {stick.Version}) gefunden.\n\nJetzt koppeln? Danach geht auch das Update übers WLAN.",
                AppName, MessageBoxButtons.YesNo, MessageBoxIcon.Question) == DialogResult.Yes)
        {
            await PairStickAsync(stick.Ip);
            return;
        }
        if (ok)
            InputDialog.Message("Der kleine BRO antwortet ✓\n\n" +
                "Wichtig: Damit nicht zwei Programme gleichzeitig steuern, jetzt bro_ai.py ausschalten:\n" +
                "• Aufgabenplanung: Aufgabe \"BRO AI Hintergrundstart\" deaktivieren\n" +
                "• Task-Manager: pythonw.exe beenden", AppName, MessageBoxButtons.OK, MessageBoxIcon.Information);
        else
            InputDialog.Message("Der kleine BRO antwortet unter dieser Adresse nicht.\n\nIst er an und im WLAN? Connect versucht es trotzdem weiter.",
                AppName, MessageBoxButtons.OK, MessageBoxIcon.Warning);
    }

    void ShowStatusBalloon()
    {
        Tip(4000, AppName, StatusText() + "\n" + StickText() + "\n" + WorkText() + (status == Status.NotPaired ? "\nHier klicken zum Koppeln." : ""), ToolTipIcon.None,
            status == Status.NotPaired ? Balloon.Pair : Balloon.None);
    }

    // ---------- Windows-Ereignisse ----------

    void OnSessionSwitch(object sender, SessionSwitchEventArgs e)
    {
        if (e.Reason == SessionSwitchReason.SessionLock) { locked = true; Log.Write("Bildschirm gesperrt."); _ = StepAsync(); }
        if (e.Reason == SessionSwitchReason.SessionUnlock) { locked = false; Log.Write("Bildschirm entsperrt."); _ = StepAsync(); }
    }

    void OnPowerModeChanged(object sender, PowerModeChangedEventArgs e)
    {
        if (e.Mode == PowerModes.Suspend)
        {
            sleeping = true;
            Log.Write("Laptop geht in den Standby -> beide BROs schlafen.");
            SendShutdownToAll();
            lastMode = "shutdown";
        }
        else if (e.Mode == PowerModes.Resume)
        {
            Log.Write("Laptop ist aus dem Standby aufgewacht.");
            sleeping = false;
            lastMode = "";
            stickLast = "";
            stick.Reset();
            stepWatch.Restart();
            // WLAN braucht nach dem Aufwachen ein paar Sekunden
            _ = Task.Delay(5000).ContinueWith(async _ => { await TickAsync(); await StickTickAsync(); }, TaskScheduler.FromCurrentSynchronizationContext());
        }
    }

    void OnSessionEnding(object sender, SessionEndingEventArgs e)
    {
        // Laptop wird heruntergefahren oder abgemeldet: beide BROs schlafen schicken
        if (shuttingDown) return;
        shuttingDown = true;
        Log.Write("Windows fährt herunter -> shutdown an beide BROs.");
        SendShutdownToAll();
        // falls das Herunterfahren abgebrochen wird: nach 1 Minute normal weitermachen
        _ = Task.Delay(60000).ContinueWith(_ =>
        {
            shuttingDown = false; lastMode = ""; stickLast = "";
            Log.Write("Herunterfahren abgebrochen, mache normal weiter.");
        }, TaskScheduler.FromCurrentSynchronizationContext());
    }

    // beide gleichzeitig, zusammen hoechstens 2,5 Sekunden (Windows wartet nicht lange)
    void SendShutdownToAll()
    {
        var tasks = new List<Task> { stick.SendQuick("shutdown") };
        string token = settings.GetToken();
        if (token != "" && !string.IsNullOrEmpty(bro.Ip))
            tasks.Add(Task.Run(() => bro.GetAsync($"/api/state?mode=shutdown&token={BroClient.Q(token)}")));
        try { Task.WaitAll(tasks.ToArray(), 2500); } catch { }
        stickLast = "shutdown";
    }

    [DllImport("kernel32.dll")]
    static extern bool SetProcessShutdownParameters(uint level, uint flags);

    // ---------- Anzeige ----------

    string StatusText() => status switch
    {
        Status.Connected => "BRO AI 2: verbunden ✓" + (broVersion != "" ? $" (v{broVersion})" : ""),
        Status.NotPaired => "BRO AI 2: gefunden, nicht gekoppelt",
        Status.Pairing => "Warte auf \"Ja\" an BRO ...",
        Status.NotFound => "BRO AI 2: nicht erreichbar",
        _ => "Suche BRO AI 2 ...",
    };

    string StickText() => !stick.Enabled ? "BRO AI: nicht eingerichtet"
        : stick.Online == true ? (stick.Smart && !stick.UseApi ? "BRO AI: verbunden, nicht gekoppelt" : "BRO AI: verbunden ✓")
            + (stick.Version != "" ? $" (v{stick.Version})" : "")
        : stick.Online == false ? "BRO AI: nicht erreichbar"
        : "Suche BRO AI ...";

    string WorkText() => $"Arbeitszeit {work.WorkMinutes / 60}:{work.WorkMinutes % 60:00} h  ·  BRO {StateName(work.State)}";

    void UpdateUi()
    {
        miTitle.Text = $"BRO AI Connect v{Version}";
        miStatus.Text = StatusText();
        miStickStatus.Text = StickText();
        miWork.Text = WorkText();
        bool paired = settings.GetToken() != "";
        miPair.Visible = !paired;
        miPair.Enabled = status != Status.Pairing;
        miUnpair.Visible = paired;
        miSay.Enabled = status == Status.Connected || stick.UseApi;
        miStickPair.Visible = !stick.UseApi;
        miStickPair.Enabled = !stickPairing;
        miStickUnpair.Visible = stick.UseApi;
        // 0.5.1: Augen leuchten, sobald mindestens ein BRO verbunden ist (BRO AI oder BRO AI 2)
        bool anyOnline = status == Status.Connected || (stick.Enabled && stick.Online == true);
        tray.Icon = anyOnline ? iconOn : iconOff;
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
        stepTimer.Stop();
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
