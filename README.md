# FPV for Windows

**FPV for Windows** ist ein nativer, softwarebasierter **5,8-GHz-Analog-FPV-Empfänger (SDR)** für Windows 10/11. Statt eines klassischen FPV-Empfängers oder UVC-Video-Grabbers nutzt die Anwendung einen günstigen **Realtek USB-3-WLAN-Adapter** (`RTL8812BU` / `RTL8822BU` / `RTL8812CU`) als Breitband-IQ-Empfänger, demoduliert analoge **PAL/NTSC-FPV-Videosignale** in Echtzeit auf der CPU und gibt sie mit minimaler Latenz über **Direct3D 11** aus.

## Demo

<p align="center">
  <a href="docs/demo.mp4">
    <img src="docs/demo.gif" alt="FPV for Windows Demo" width="360" />
  </a>
</p>

<p align="center">
  <a href="docs/demo.mp4">Original-Video in voller Qualität (MP4) öffnen</a>
</p>

---

## Funktionsumfang

### 1. Channel (Kanäle, Pilotennamen & Sendersuchlauf)
- Alle gängigen 5,8-GHz-FPV-Bänder: **Raceband (`R`)**, **Fatshark (`F`)**, **Boscam A (`A`)**, **Boscam B (`B`)**, **Boscam E (`E`)** und **Lowband (`L`)**.
- 8 interaktive Kanal-Kacheln pro Band mit Frequenzanzeige, Signalstärkebalken und **direkter MHz-Frequenzeingabe** (freies Abstimmen im 5,8-GHz-Bereich).
- **Alle-Bänder-Kanalmatrix (`Alle Kanäle`, Taste `C`):** Zeigt alle **6 Bänder × 8 Kanäle (48 Kanäle)** gleichzeitig auf einem Bildschirm — mit grüner Live-Hervorhebung, Signalbalken, PAL/NTSC- und dB-Anzeige auf jedem Kanal, sobald ein Signal erkannt wird. Per **Rechtsklick** auf eine Kachel lassen sich eigene **Pilotennamen / Labels** pro Kanal vergeben und dauerhaft speichern.
- **Automatischer Band-Scan (*Scan (Alle)*, Taste `S`):** Durchsucht alle 5,8-GHz-Bänder komplett nach analogen Videosignalen (PAL/NTSC) und markiert alle gefundenen Sender direkt in der 6×8-Matrix sowie in der Sender-Tabelle.

### 2. Spectrum (Live-Spektrumanalysator & GPU-Wasserfall)
- Kontinuierlicher **Band-Sweep** mit interaktivem Pegeldiagramm (dB über Grundrauschen) und zuschaltbarem **GPU-Wasserfall-Spektrogramm** (zeitlicher Verlauf aller Sender & Störungen).
- Kanalraster & automatische Erkennung für:
  - **Analog** (alle 6 Bänder)
  - **DJI** (**V1/V2**, **O3**, **O4**)
  - **HDZero** (inkl. *HDZero narrow*)
  - **5-GHz-WLAN (Wi-Fi)** (aktiv und im Leerlauf / *idle*)
- **Direkt-Tuning per Klick** auf einen analogen Träger im Spektrum inkl. Maus-Fadenkreuz (MHz/dB). *(Hinweis: Digitale Videosysteme wie DJI/HDZero werden im Spektrum erkannt und angezeigt, die Live-Videoanzeige unterstützt ausschließlich analoges FPV-Video.)*

### 3. Signal (HF, Diversity & Demodulation)
- **Abtastrate (*Sample rate*):** **40 MS/s** (volle Kanalbreite, ermöglicht Offset-Tuning) oder **20 MS/s** (entlastet USB & CPU; bei Aussetzern schaltet die App automatisch von 40 auf 20 MS/s zurück).
- **2-Antennen-Diversity:**
  - **Combine (A + B):** Maximal-Ratio-Combining beider Antennen gegen Fading.
  - **Best:** Wählt automatisch die jeweils sauberere Antenne (geringere CPU-Last).
  - **Off:** Nur Antenne A.
  - Live-Anzeige der SNR-Werte (Antenne A, Antenne B, kombiniert).
- **Gain:** **Auto** (regelt bei nahen, übersteuernden Sendern herunter) oder **Manual** (`0–45 dB`).
- **Offset-Tuning (*Neben dem Kanal abstimmen*):** Hält den DC-Blind-Spot des Chips bei 40 MS/s aus dem Bild (vermeidet Streifen am linken Bildrand / Geisterkonturen).
- **Blind Spot Repair:** Software-DC-Korrektur für starke Signale bei 20 MS/s oder ohne Offset-Tuning.

### 4. Picture & GPU-Bildverarbeitung (minimale Latenz)
- **Comb Filter (Kammfilter):** Reduziert Regenbogen-Farbsäume an OSD-Text und feinen Details.
- **Smooth Lines:** Deinterlacing / geglättete Diagonalen ohne Treppeneffekte.
- **Direct3D-11-Shader-Nachbearbeitung (GPU):** Regler für **Kontrast**, **Farbsättigung**, **Gamma**, **5-Tap-Nachschärfung (Sharpen)**, **Overscan-Randbeschnitt (`0–8 %`)** gegen flackernde PAL/NTSC-Austastzeilen sowie einstellbares **Signal-Hold-Timeout** mit sanfter Ausblendung bei Signalverlust.
- **Vsync:** Bei deaktiviertem Vsync werden Bildzeilen-Streifen sofort beim Eintreffen per **Direct3D 11 + DXGI Allow-Tearing** ausgegeben (minimale Latenz).
- **SSE2-SIMD & Windows-Echtzeit-Scheduling:** Der DSP- und Diversity-Pfad nutzt native x86-64-SSE2-Intrinsics, Windows MMCSS (`Pro Audio`), deaktiviertes EcoQoS-Power-Throttling und `1 ms`-Timer-Auflösung für geringere CPU-Last und stabilere Frametimes.
- **Latenz- & CPU-Überwachung:** Anzeige der geschätzten Bildverzögerung (oben/unten ms) und automatische Warnung bei CPU-Überlastung.

### 5. View (Desktop-Workstation, HUD & Goggles-Modus)
- **Native Windows-Desktop-Oberfläche:** **High-DPI-Skalierung** (auch bei Multi-Monitor-Wechsel), **mit der Maus verschiebbare Splitter** für Seitenleiste & Spektrum-Dock, gespeicherte Fenstergeometrie und automatische **Display-Wachhaltefunktion** während Empfang/Aufnahme.
- **Kompaktes Video-HUD:** Im Theater- (`H`) oder Vollbildmodus (`F11`) blendet ein dezentes Eck-HUD optional Kanal, Pilotennamen, SNR, Latenz und REC-Status ein.
- **Seitenverhältnis & Einpassung:** `4:3` oder `16:9`, *Black bars (Fit)*, *Stretch* oder *Crop*, plus stufenlose Bildgröße (`50 % – 150 %`).
- **Goggles-Modus (Side-by-Side):** Zwei Bilder nebeneinander (linkes/rechtes Auge) für VR-/FPV-Brillen mit Einstellungen für **Augenabstand (*Eye spacing*)**, **horizontalen/vertikalen Versatz** und eigene Skalierung.

### 6. DVR, Screenshots, IQ-Replay & USB-Tools
- **MP4-DVR-Aufnahme (`R`):** Nimmt das empfangene FPV-Video direkt als **H.264-`.mp4`** über Windows Media Foundation auf (ohne externe Codecs oder FFmpeg).
- **PNG-Screenshots (`F12`):** Speichert sofort einen verlustfreien Snapshot des aktuellen Videobilds im Aufnahmeordner.
- **Offline `.cs16`-IQ-Replay:** Spielt zuvor aufgezeichnete `.cs16`-/`.json`-Rohdaten erneut durch den kompletten Analog-Demodulator ab — ideal zum Testen und Vergleichen von Filter- und Bildsettings ohne angeschlossene Hardware.
- **USB-Diagnose & Multi-Adapter:** Automatische Adapter-Erkennung, Adapter-Auswahl-Dropdown, USB-Hotplug, **USB-2 → USB-3-Umschaltung**, **1-Klick-Buttons für Zadig-Download & Windows-Geräte-Manager**, **Testbild**, **USB-Stream-Test**, **IQ-Rohdaten-Aufnahme** und integrierter **Live-Log-Viewer**.

---

## Unterstützte Hardware

Benötigt wird ein **USB-3-WLAN-Adapter mit Realtek-RTL8812BU-/RTL8822BU-Chipsatz** (oder `RTL8812CU`/`RTL8822CU`) an einem **echten USB-3-Port** (ohne USB-2-Kabel oder USB-2-Hub):

| Adapter / Chipsatz | USB VID:PID | Hinweis |
|---|---|---|
| **Realtek RTL8812BU / RTL8822BU** (generisch, Comfast, etc.) | `0BDA:B812`, `0BDA:B82C` | Empfohlen (USB 3, 2T2R Diversity, 40 MS/s) |
| **TP-Link Archer T4U v3** | `2357:0115` | Empfohlen (RTL8812BU, USB 3, 2T2R) |
| **TP-Link Archer T3U Plus** | `2357:012D` | RTL8812BU, USB 3 |
| **TP-Link Archer T4U Plus** | `2357:0138` | RTL8812BU, USB 3 |
| **Realtek RTL8812CU / RTL8822CU** | `0BDA:C812`, `0BDA:C82C` | Unterstützt (je nach Stick USB-2-limitiert) |

---

## Einrichtung unter Windows (WinUSB-Treiber mit Zadig)

Standardmäßig bindet Windows den normalen Realtek-WLAN-Treiber an den USB-Stick. Damit **FPV for Windows** über `libusb` direkt auf den Chip zugreifen kann, muss einmalig der **WinUSB-Treiber** installiert werden.

### Schritt-für-Schritt-Anleitung mit Zadig

1. **Adapter anstecken:** Stecke deinen Realtek-USB-Adapter direkt in einen **USB-3-Anschluss** (blau/SS) deines PCs.
2. **Zadig laden & starten:** Lade **[Zadig](https://zadig.akeo.ie/)** herunter und starte es (mit Administratorrechten).
3. **Alle Geräte anzeigen (wichtig!):**  
   Wenn unten links **`0 devices found.`** steht, klicke oben in der Menüleiste auf:
   - **Options → List All Devices** (Häkchen setzen)  
   *(Die Option „Ignore Hubs or Composite Parents“ sollte angehakt bleiben.)*
4. **Adapter auswählen:** Wähle im Dropdown-Menü deinen WLAN-Adapter aus (z. B. `802.11ac NIC`, `Realtek ...` oder `TP-Link ...` mit USB ID **`0BDA B812`** bzw. **`2357 0115`** / **`012D`** / **`0138`**).
5. **WinUSB installieren:** Wähle rechts neben dem grünen Pfeil **`WinUSB`** aus und klicke auf **Replace Driver** (bzw. **Install Driver**).
6. **FPV for Windows starten:** Starte `build\fpv_for_windows.exe`. Die App erkennt den Adapter automatisch und initialisiert ihn (~5 Sekunden).

> **Wichtiger Hinweis zum USB-3-Moduswechsel:**  
> Viele RTL8812BU-Adapter melden sich nach dem Anstecken zunächst im **USB-2-Modus** an. **FPV for Windows** schaltet den Adapter beim ersten Verbinden automatisch auf **USB 3 (SuperSpeed)** um, wodurch sich das Gerät kurz neu am PC anmeldet.  
> Falls Windows nach dem Umschalten für das USB-3-Gerät noch einmal den alten Realtek-Treiber lädt (Status in der App: *„WinUSB-Treiber fehlt“*), öffne Zadig einfach **ein zweites Mal**, wähle den jetzt im USB-3-Modus laufenden Adapter erneut aus und klicke noch einmal auf **Replace Driver** → **WinUSB**. Danach merkt sich Windows den Treiber dauerhaft.

### Treiber wieder rückgängig machen (zurück zum normalen WLAN-Stick)
Falls du den Stick später wieder als regulären WLAN-Adapter unter Windows nutzen möchtest:
1. Öffne den **Windows Geräte-Manager** (`Win + X` → *Geräte-Manager*).
2. Klappe **USB-Geräte** (oder *Universal Serial Bus devices*) auf.
3. Rechtsklick auf den Realtek-/TP-Link-Adapter → **Gerät deinstallieren** → Häkchen bei **„Es wird versucht, den Treiber für dieses Gerät zu entfernen“** setzen → **Deinstallieren**.
4. Stick kurz abziehen und wieder anstecken — Windows installiert automatisch wieder den normalen WLAN-Treiber.

---

## Bedienung & Tastenkürzel

- **Starten:** `build\fpv_for_windows.exe`
- **Optionale Startparameter:**
  - `fpv_for_windows.exe --testcard` — startet direkt mit aktivem Testbild (ohne Hardware testbar)
  - `fpv_for_windows.exe --fullscreen` — startet direkt im Vollbildmodus
- **Tastenkürzel & Maussteuerung:**
  - **`C`**: **Alle Bänder & 48 Kanäle** (6×8 Kanalmatrix mit Live-Signalanzeige; **Rechtsklick** setzt Pilotennamen) öffnen / schließen
  - **`1` – `8`**: Kanal 1 bis 8 im aktuellen Band direkt wählen
  - **`[` / `]`** oder **`←` / `→`**: Vorheriger / nächster Kanal
  - **`S`**: Automatischen Band-Scan starten / stoppen
  - **`R`**: **MP4-DVR-Aufnahme** starten / stoppen
  - **`F12`**: **PNG-Screenshot** des aktuellen Videobilds speichern
  - **`G`**: Dockbaren 5,8-GHz-Spektrumanalysator + GPU-Wasserfall ein- / ausblenden (Maus-Fadenkreuz & Klick-zum-Tunen; oberer Rand per Maus ziehbar)
  - **`Tab`** oder **`M`**: Rechte Inspector-Seitenleiste ein- / ausblenden (linker Rand per Maus ziehbar)
  - **`H`** oder **`Esc`**: Alle UI-Leisten ausblenden (reines Videobild mit optionalem Eck-HUD)
  - **`F11`**, **`Alt + Enter`** oder **Doppelklick auf das Videobild**: Vollbild ein / aus

Alle Einstellungen, Logs und IQ-Aufnahmen werden gespeichert unter:
```text
%APPDATA%\FPV-for-Windows\
├── settings.ini
├── fpv_for_windows.log
└── recordings\
```

---

## Fehlerbehebung

- **Zadig zeigt `0 devices found.`:** Im Menü **Options → List All Devices** aktivieren.
- **`WinUSB-Treiber fehlt (LIBUSB_ERROR_NOT_SUPPORTED)`:** WinUSB in Zadig für den Adapter installieren (und ggf. nach dem automatischen USB-2 → USB-3-Wechsel einmal wiederholen).
- **`Nur USB 2 erkannt`:** Stelle sicher, dass der Stick direkt an einem USB-3-Port hängt (kein USB-2-Kabel/Hub). Im Tab **USB & Tools** kannst du zusätzlich **USB 3 Switch erzwingen** ausprobieren.
- **CPU-Überlastung / Bildruckler:** Im Tab **Picture** *Comb Filter* oder *Smooth Lines* deaktivieren oder im Tab **Signal** *Diversity* auf *Best/Off* bzw. *Sample rate* auf *20 MS/s* stellen.

---

## Selbst kompilieren

Voraussetzungen: **Visual Studio 2022** oder **Visual Studio 2022 Build Tools** (mit *Desktopentwicklung mit C++*, CMake & Ninja).

```cmd
scripts\build.bat
```

Die fertige ausführbare Datei liegt anschließend unter:
```text
build\fpv_for_windows.exe
```

Optional alle 9 Unit-Test-Suites der DSP-, Radio-, Spektrum- und Klassifikations-Engine ausführen:
```cmd
ctest --test-dir build --output-on-failure
```

---

## Lizenz & Open-Source-Hinweise

Veröffentlicht unter **GNU General Public License v2.0 (`GPL-2.0-only`)** — vollständiger Lizenztext in [LICENSE](LICENSE).  
Eine Übersicht aller eingebundenen Open-Source-Bibliotheken und ihrer Lizenzen befindet sich in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
