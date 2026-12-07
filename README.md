# Font-Installer für GeoWorks 1

Zeigt Schriftdateien (`*.FNT`) von GeoWorks Ensemble 1.2 (Kernel 1.28) an, prüft Umlaute, ß und das Euro-Zeichen und installiert sie: kopiert sie nach `GEOWORKS\FONT` oder löscht sie dort. Mit Schriftprobe, druckbarem Probeblatt, Hilfe- und Info-Fenster (beide mit Esc zu schließen) und der echten Dateiauswahl von GeoWorks zum Öffnen. Vorbild ist der „Font Viewer“ (FONTVIEW.GEO) aus PC/GEOS 2 / FreeGEOS; geschrieben in 8086-Assembler mit dem [pcgeos-1-sdk-v2](https://github.com/dnesbitt142/pcgeos-1-sdk-v2).

Installation und Bedienung: [LIESMICH.TXT](LIESMICH.TXT). **English edition:** [`dist/FNTINSEN.GEO`](dist/FNTINSEN.GEO) („Font Installer“, token FNTE), see [README.TXT](README.TXT). Das fertige Programm: [`dist/FNTINST.GEO`](dist/FNTINST.GEO) – nach `GEOWORKS\WORLD` kopieren.

## Ansicht

![Font-Installer](test/bilder/schrift.png)

## Aufbau

| Datei | Inhalt |
|---|---|
| `src/fntinst.nasm` | Hauptprogramm, Start mit Dokument (GeoManager) |
| `src/font.inc` | FNT-Kopf lesen, Zeichenprüfung, Euro-Erkennung (Bitmap und Nimbus-Umriss) |
| `src/fileops.inc` | GEOWORKS\FONT finden, vergleichen, kopieren, löschen (FileDelete = Kernel 56) |
| `src/opendlg.inc` | Öffnen mit der Dateiauswahl von GeoWorks (GenFileSelector, wie im PDF-Betrachter) |
| `src/info.inc`, `src/logo.inc` | Fenster „Info über Font-Installer“ mit JME-Logo (wie BeispielApp/Translator) |
| `src/paint.inc`, `src/glyph.inc` | Anzeige, Schriftprobe, eigenes Zeichnen der Bitmap-Zeichen |
| `src/dialog.inc` | Fragefenster Ja/Nein |
| `src/print.inc` | Probeblatt über den PrintControl |
| `tools/postbuild.pl` | Menüs, Knopfleiste, Dialoge, Hilfe-/Info-Fenster, PrintControl, Symbol |
| `tools/fntinfo.py` | dieselbe Prüfung in Python (Referenz) |
| `test/emu.py`, `test/t*.py` | Emulator mit nachgebildetem Kernel und Dateisystem, Testabläufe |

`src/` ist UTF-8; `tools/mkroman.py` schreibt `app/` (deutsch) und `app-en/` (englisch, `%define ENGLISH`) im GEOS-Zeichensatz. Englische Texte stehen in `%ifdef ENGLISH`-Blöcken, die Hilfe in `tools/help_en.txt`; `build.sh` baut beide Ausgaben.

## Lizenz

Copyright 2026 Johannes Möller – Apache License 2.0, siehe [LICENSE](LICENSE).
