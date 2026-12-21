namespace BroAiConnect;

// Smart Work Timer (wie in bro_ai.py 9.9):
// - 5 Minuten ohne Maus/Tastatur: BRO sucht dich   ("look")
// - 10 Minuten ohne Eingabe: BRO schlaeft, Arbeitszeit wird auf 0 gesetzt ("idle")
// - zurueck nach so einer langen Pause: "Da bist du ja wieder!" ("break", nur einmal)
// - 120 Minuten Arbeit am Stueck: Pause-Erinnerung ("angry") bis zur naechsten langen Pause
// - sonst: wach und freundlich ("work")
public class WorkTimer
{
    public string State { get; private set; } = "work";
    public double WorkSeconds { get; private set; }
    public int WorkMinutes => (int)(WorkSeconds / 60);

    bool longBreak = false;   // gerade lange Pause (Arbeitszeit schon zurueckgesetzt)
    bool angry = false;       // Pause-Erinnerung laeuft

    // jede Sekunde aufrufen. idle = Sekunden ohne Eingabe, elapsed = Sekunden seit dem letzten Aufruf
    // Rueckgabe: Text fuers Protokoll, wenn etwas Besonderes passiert ist
    public string Step(double idle, double elapsed, bool locked, Settings s)
    {
        string note = null;
        double look = s.LookMinutes * 60, sleep = s.SleepMinutes * 60, limit = s.WorkLimitMinutes * 60;

        if (idle >= sleep)
        {
            if (!longBreak)
            {
                longBreak = true;
                angry = false;
                WorkSeconds = 0;
                note = "Lange Pause erkannt, Arbeitszeit zurückgesetzt.";
            }
            State = "idle";
            return note;
        }
        if (locked) { State = "idle"; return null; }    // Bildschirm gesperrt: schlafen
        if (idle >= look) { State = "look"; return null; }

        // Laptop wird benutzt
        if (longBreak)
        {
            longBreak = false;
            angry = false;
            WorkSeconds = 0;
            State = "break";
            return "Willkommen zurück! Neuer Arbeitsabschnitt.";
        }
        WorkSeconds += elapsed;
        if (WorkSeconds >= limit && !angry)
        {
            angry = true;
            note = $"{s.WorkLimitMinutes} Minuten gearbeitet -> Pause-Erinnerung";
        }
        State = angry ? "angry" : "work";
        return note;
    }
}
