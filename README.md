# BRO AI

Code für **BRO AI 2** (Schreibtisch-BRO auf dem Freenove ESP32-S3 Display 2,8″ mit Touch) und **BRO AI Connect** (Windows-Programm, das den Laptop mit BRO verbindet). Ein Projekt vom Bro Kartell.

| Ordner | Was | Aktuell |
|---|---|---|
| `BRO_AI/` | Firmware für BRO AI, den kleinen BRO (M5StickC Plus2, Arduino) | 13.0 (in Arbeit) |
| `BRO_AI_2/` | Firmware für BRO AI 2 (Arduino) | v1.0 |
| `BRO_AI_Connect/` | Windows-Programm (C#, .NET 8), steuert BRO AI und BRO AI 2 | 0.3.1 |

Fertige Dateien liegen im Ordner **[`update/`](update)** (Datei anklicken → *Download*).

## Updates

Ab BRO AI 2 v0.6 und BRO AI Connect 0.2 geht alles übers WLAN:

- **Automatisch:** BRO AI Connect schaut alle 6 Stunden hier im Ordner `update/` nach. Gibt es etwas Neues, kommt unten rechts eine Meldung. Ein Klick installiert die neue BRO-Firmware (BRO zeigt einen Fortschrittsbalken und startet neu) und danach die neue Version von BRO AI Connect.
- **Von Hand:** Rechtsklick auf das BRO-Symbol → *Nach Updates suchen...*
- **Ohne Connect, im Browser:** `http://bro-ai-2.local/update` → *Update erlauben* → auf BRO „Ja“ tippen → `.bin`-Datei aus dem Ordner `update/` hochladen.

Bricht ein Update ab, läuft BRO mit der alten Version weiter. Im Notfall geht es immer per USB-Kabel aus der Arduino IDE.

## Der Ordner `update/`

- `version.json` – die aktuellen Versionen und Dateinamen, z. B. `"connect": "0.2"`, `"bro_ai_2": "0.6"`, dazu `notes` (was neu ist)
- `BRO_AI_2_v….bin` – Firmware für das Update übers WLAN (Version im Namen, damit GitHubs Zwischenspeicher nie eine alte Datei liefert)
- `BRO_AI_Connect_….zip` – `BRO AI Connect.exe` (braucht die .NET 8 Desktop Runtime)

## Selbst bauen

**BRO AI 2** (Arduino IDE): Paket „esp32 by Espressif Systems“ (3.x), Bibliothek „LovyanGFX“, Board „ESP32S3 Dev Module“, Flash Size 16MB, PSRAM „OPI PSRAM“, USB CDC On Boot „Enabled“, Partition Scheme „16M Flash (3MB APP/9.9MB FATFS)“. Alle drei Dateien im Ordner `BRO_AI_2` (`bro_fonts.h` enthält die Schrift „Inter“, SIL Open Font License).

**BRO AI Connect:** .NET 8 SDK, im Ordner `BRO_AI_Connect`:

```
dotnet publish -c Release -p:SelfContained=false -p:EnableCompressionInSingleFile=false -o fertig
```

## Sicherheit

- Im Code stehen keine Passwörter. WLAN und Stadt werden beim ersten Start am Handy eingegeben und nur auf BRO gespeichert.
- BRO nimmt Befehle und Updates nur vom gekoppelten Laptop an (Schlüssel nach „Ja“ auf dem Display) oder nach „Ja“ auf dem Display im Browser.
