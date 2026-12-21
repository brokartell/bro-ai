# Hinweise für Claude

Repo des Bro Kartell für BRO AI (kleiner BRO, M5StickC Plus2, Firmware ab 13.0), BRO AI 2 (Firmware) und BRO AI Connect (Windows-Programm). Ausführliche Doku steht im Obsidian-Vault `brokartell/notizen` (Notizen „BRO AI“, „BRO AI 2“ und „BRO AI Connect“).

- Antworten und Kommentare auf Deutsch, einfach erklärt (Hobby-Projekt mit Kindern).
- **Keine Passwörter, WLAN-Namen, Städte oder Tokens** in Code, Commits oder Releases.
- Name: „BRO AI 2“, nicht „BRO 2.0“.
- Nur veröffentlichen/dokumentieren, was der Nutzer bestätigt hat; vor einem Release kompilieren.
- Versionen hochzählen: `FW_VERSION` in `BRO_AI/BRO_AI.ino` bzw. `BRO_AI_2/BRO_AI_2.ino`, `Version` in `BRO_AI_Connect/TrayApp.cs` und `<Version>` in der `.csproj`.

## Update veröffentlichen

BRO AI Connect liest `https://raw.githubusercontent.com/brokartell/bro-ai/main/update/version.json` (GitHub-Releases kann diese Sitzung nicht anlegen, deshalb der Ordner).

1. Firmware BRO AI: arduino-cli, FQBN `esp32:esp32:m5stack_stickc_plus2:PartitionScheme=default_8MB`, Bibliothek M5Unified → `update/BRO_AI_<VERSION>.bin`; in `version.json` `bro_ai` und `bro_ai_file`.
1. Firmware BRO AI 2: arduino-cli mit esp32 3.x, FQBN `esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,CDCOnBoot=cdc,PartitionScheme=app3M_fat9M_16MB` → die App-`.bin` (nicht merged/bootloader) als `update/BRO_AI_2_v<VERSION>.bin` (alte Datei löschen).
2. Connect: `dotnet publish -c Release -p:SelfContained=false -p:EnableCompressionInSingleFile=false` (Windows-Desktop-SDK nötig), `BRO AI Connect.exe` in `update/BRO_AI_Connect_<VERSION>.zip` (alte Datei löschen).
3. `update/version.json`: `connect`, `connect_file`, `bro_ai_2`, `bro_ai_2_file`, `notes`.
4. Dateinamen immer mit Version: raw.githubusercontent.com speichert ca. 5 Minuten zwischen, gleiche Namen würden sonst alte Dateien liefern.
5. Erst veröffentlichen, wenn der Nutzer die Version getestet hat (oder er ausdrücklich zum Testen darum bittet).
