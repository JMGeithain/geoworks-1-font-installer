; SPDX-License-Identifier: Apache-2.0
; Copyright 2026 Johannes Möller
;
; Font-Installer für GeoWorks Ensemble 1.2 (Kernel 1.28), Idee nach dem
; „Font Viewer“ (FONTVIEW.GEO) aus PC/GEOS 2 / FreeGEOS.
; 8086, NASM, SDK pcgeos-1-sdk-v2 (ensemble12). Menüs, Knopfleiste,
; Fragefenster, Hilfe- und Info-Fenster, Druckdialog und Symbol legt
; tools/postbuild.pl an (aufgebaut wie GeoZeit und GWTEST).
;
; Diese Datei ist UTF-8. tools/mkroman.py schreibt app/ im GEOS-Zeichensatz.
;
; Aufgaben:
;  * eine .FNT-Datei zeigen (Doppelklick im GeoManager oder Datei > Öffnen)
;  * prüfen: Umlaute, ß und das Euro-Zeichen (Platz DBh: € oder nur (alt: Waehrungszeichen))
;  * liegt sie in GEOWORKS\FONT? nein -> kopieren anbieten, ja -> löschen
;  * Probeblatt drucken
;
; Kernelaufrufe (alle schon in GeoZeit, GeoMaler, GWTEST benutzt, dazu
; FileDelete 56 wie in NINFNT.GEO und DESKTOP.GEO von GeoWorks 1.28):
;   MemAlloc 0, MemFree 2, MemLock 5, MemUnlock 6, FileSetCurrentPath 51,
;   FileOpen 52, FileCreate 53, FileClose 54, FileDelete 56, FileRead 58,
;   FileWrite 59, FilePos 60, FileEnum 65, FilePushDir 73, FilePopDir 74,
;   FileGetCurrentPath 75, FileSetStandardPath 76 (4 = FONT, wie NINFNT),
;   GeodeGetProcessHandle 149, GeodeGetResourceHandle 150, ObjMessage 169, GrCreateState 211,
;   GrDestroyState 212, GrApplyTranslation 310, GrDrawRect 316,
;   GrDrawBitmap 326, GrDrawText 330, GrFillRect 336, GrSetLineColor 346, GrSetAreaColor 355,
;   GrSetTextColor 359, GrSetTextStyle 362, GrSetFont 366,
;   GrGetWinBounds 440, GrBeginUpdate 446, GrEndUpdate 447,
;   ObjCallSuperNoLock 489.
; Leseführung durch das Programm (nur src/ ist die Quelle; app/ und
; app-en/ erzeugt tools/mkroman.py daraus im GEOS-Zeichensatz und
; werden nicht von Hand geändert):
;   1. Diese Datei: Konstanten, Arbeitsblock-Aufbau, Lebenslauf,
;      Start mit Dokument und kleine Text-/Zahlenhilfen.
;   2. font.inc: .FNT-Datei lesen, Kopf prüfen, Zeichen- und
;      Euro-Prüfung, Vorschau-Block aus der Datei.
;   3. fileops.inc: GEOWORKS\FONT finden, Lage der Datei klären,
;      kopieren und löschen samt Fragen und Meldungen.
;   4. paint.inc/glyph.inc: Seite zeichnen, Angaben, Zeichenprüfung
;      und Schriftprobe (GeoWorks selbst oder aus der Datei).
;   5. input/dialog/opendlg/info/print: Tasten und Menüs, Frage-
;      fenster, echte Dateiauswahl, Info-Fenster, Probeblatt.
; Der Zustand steht fast ganz im Arbeitsblock (Segment V_BSEG,
; Felder K_*); die DGROUP-Werte V_* sind Fenster-, Zeichen- und
; Zwischengrößen. ES zeigt in den meisten Routinen auf den
; Arbeitsblock und wird frisch gesetzt, weil Aufrufe es ändern.
%include "ensemble12.inc"
; %define TRACE_ON   ; Testfassung mit GEOWORKS\FITRACE.TXT
%ifdef TRACE_ON
%macro TRACE 1
 call trace_cs
 db %1,0
%endmacro
%else
%macro TRACE 1
%endmacro
%endif
%define PROCESS_CLASS 0x40

; DGROUP-Variablen: feste Plätze oberhalb der Methodentabelle.
; V_BSEG/V_BHAN ist der gesperrte Arbeitsblock für die ganze
; Laufzeit, V_GSEG/V_GHAN der Vorschau-Block genau einer Bitmap-
; Größe (wird je Schrift neu geholt und freigegeben), V_CSEG der
; Kopier-/Vergleichspuffer nur während dieser Vorgänge. V_WIN ist
; das Hauptfenster, V_INFO unterscheidet davon das Info-Fenster.
; V_ASK trägt die offene Frage; Werte ab 100h bedeuten: Frage nach
; dem ersten Zeichnen stellen, weil das Fenster dann erst steht.
; V_LOADED/V_PSZ entscheiden, wer die Vorschau zeichnet: GeoWorks
; selbst, wenn es die Schrift schon kennt, sonst das Programm aus
; der Datei. Die übrigen V_* sind Schreibzeile, Grenzen und Suche.
; ---- DGROUP-Variablen 0xAC..0xFF (die Methodentabelle endet darunter) ----
%define V_BSEG    0xAC      ; Arbeitsblock (bleibt gesperrt)
%define V_BHAN    0xAE
%define V_GSEG    0xB0      ; Bitmap-Größe für die Vorschau (genau so groß wie nötig)
%define V_GHAN    0xB2
%define V_WIN     0xB4      ; letztes Fenster, 0 = zu
%define V_INIT    0xB6
%define V_FW      0xB8      ; Fenstergröße
%define V_FH      0xBA
%define V_OX      0xBC      ; Ursprung der Ansicht
%define V_OY      0xBE
%define V_MODE    0xC0      ; 0 Schrift, 2 leer (noch keine Datei)
%define V_SCR     0xC2      ; senkrecht gerollt
%define V_CONTH   0xC4      ; Höhe des Inhalts
%define V_ASK     0xC6      ; offene Frage (Q_*)
%define V_ALB     0xC8      ; Kopie des Startblocks (Dokument), 0 = keiner
%define V_SIZE    0xCA      ; Berkeley-Größe für Beschriftungen
%define V_CSEG    0xCC      ; Puffer zum Kopieren/Vergleichen (nur solange gebraucht)
%define V_WTAB    0xCE
%define V_ACCL    0xD0
%define V_ACCH    0xD2
%define V_INFO    0xD4      ; 1 = Info-Fenster offen
%define V_NENT    0xDA
%define V_TMP     0xDE
%define V_TMP2    0xE0
%define V_CY      0xE2      ; Schreibzeile
%define V_FH2     0xE4      ; Datei-Handle 2 (Vergleich, Kopie)
%define V_FH1     0xE6      ; Datei-Handle 1
%define V_PRN     0xE8      ; 1 = es wird gedruckt (andere Grenzen)
%define V_PW      0xEA      ; Breite der Zeichenfläche (Bildschirm / Papier)
%define V_GZ      0xEC      ; Vergrößerung beim eigenen Zeichnen
%define V_GX      0xEE      ; Stift beim eigenen Zeichnen
%define V_GY      0xF0
%define V_GXR     0xF2      ; rechte Grenze beim eigenen Zeichnen
%define V_LOADED  0xF4      ; 1 = GeoWorks kennt die Schrift (Vorschau mit GrSetFont)
%define V_PSZ     0xF6      ; Punktgröße der Vorschau aus der Datei (0 = keine)
%define V_LH      0xF8      ; Zeilenhöhe
%define V_BEST    0xFA      ; Suche: bester Eintrag
%define V_BPT     0xFC      ; Suche: beste Punktgröße
%define V_SMP     0xFE      ; Größe der Probezeile

; Arbeitsblock-Aufbau (K_*): erst Pfade und Namen (die Datei,
; GEOWORKS\FONT, Dateiliste, Laden), dann die ausgewerteten Kopf-
; Angaben und die Lage-Ergebnisse K_INST/K_SAME/K_IDF/K_SYS, die
; fileops.inc füllt und Anzeige, Fragen und Löschen auswerten.
; K_SZ hält bis zu 16 Bitmap-Einträge, K_OUT den gewählten Umriss.
; Danach Meldungs-, Frage- und Zeilenpuffer, Dateikopf, Zeichen-
; tabelle, Umrisspunkte, Dateilisten-Puffer und Druckwerte.
; K_CHK/K_ABC sind die Zeichenprüfung: je Zeichen 0 fehlt,
; 1 teilweise, 2 vorhanden. K_SIZE ist die Blockgröße insgesamt.
; Die Feldgrößen sind Obergrenzen; wer sie ändert, muss alle
; folgenden Offsets mitziehen, weil sie fest verdrahtet sind.
; ---- Arbeitsblock ----
%define K_NAME    0         ; DOS-Dateiname der Schrift (13)
%define K_CDISK   14        ; Laufwerk und Ordner der Datei (kanonisch)
%define K_CDIR    16        ; 128
%define K_FDISK   144       ; GEOWORKS\FONT (kanonisch)
%define K_FDIR    146       ; 128
%define K_DIR     274       ; Ordner der Dateiliste, 128
%define K_LPATH   402       ; Ordner beim Laden, 128
%define K_LDISK   530
%define K_HAVE    532       ; 1 = eine Schrift ist geladen
%define K_ID      534       ; Font-ID
%define K_MAKER   536
%define K_FAM     538
%define K_FACE    540       ; Name, 21
%define K_NSZ     562       ; Zahl der Bitmap-Einträge (höchstens 16)
%define K_NOUT    564       ; Zahl der Umrisse
%define K_FSZ     566       ; Dateigröße (dword)
%define K_INST    570       ; 1 = die Datei liegt in GEOWORKS\FONT
%define K_SAME    572       ; FONT hat denselben Namen: 0 nein, 1 gleich, 2 andere Fassung
%define K_IDF     574       ; Datei in FONT mit derselben ID (13), leer = keine
%define K_SYS     588       ; 1 = Systemschrift (nicht löschen)
%define K_COPIED  590       ; 1 = in dieser Sitzung kopiert (noch nicht geladen)
%define K_GONE    592       ; 1 = gelöscht
%define K_EURO    594       ; 0 fehlt, 1 nur (alt: Waehrungszeichen), 2 €, 3 vorhanden, Form unklar
%define K_MSGC    604       ; Farbe der Meldung: 0 grün, 1 rot, 2 blau
%define K_ESZ     606       ; Größe, aus der das Euro-Ergebnis stammt (0 = Umriss)
%define K_SZ      608       ; 16 Einträge * 10 Bytes (Stil, Punkt, Datengröße, Lage)
%define SZ_STYLE  0
%define SZ_PT     2
%define SZ_DSZ    4
%define SZ_POSL   6
%define SZ_POSH   8
%define K_OUT     768       ; Umriss: Kopf-Lage/-Größe, Teil 2 Lage (des ersten, Stil 0)
%define K_OHOL    768
%define K_OHOH    770
%define K_OHSZ    772
%define K_OP2L    774
%define K_OP2H    776
%define K_OSTY    778
%define K_OP1L    780       ; Umriss Teil 1 Lage
%define K_OP1H    782
%define K_MSG     800       ; Meldungszeile, 200
%define K_ASKT    1000      ; Text der Frage, 400
%define K_TXT     1400      ; freie Zeile, 200
%define K_HDR     1600      ; Dateikopf, 1024
%define HDR_MAX   1024
%define K_TAB     2624      ; FontBuf-Kopf + Zeichentabelle / Zeichendaten, 2400
%define TAB_MAX   2400
%define K_PTS     5024      ; Umrisspunkte, 240 * 4
%define PTS_MAX   240
%define K_SCANT   5984      ; Name einer FONT-Datei beim Durchsuchen (13)
%define K_NAMES   6000      ; Dateiliste: 200 Zeilen * 16
%define NAME_SZ   16
%define NAME_TY   14        ; 0 Datei, 1 Ordner, 2 [..]
%define MAX_ROW   200
%define K_ENT     9200      ; FileEnum-Puffer: 120 * 22
%define ENT_SIZE  22
%define ENT_NAME  9
%define MAX_ENT   120
%define K_PASS    11850
%define K_SKIP    11852
%define K_PCH     11854     ; PrintControl
%define K_PCC     11856
%define K_PGS     11858     ; GString beim Drucken
%define K_PML     11860
%define K_PMT     11862
%define K_PPW     11864
%define K_PPH     11866
%define K_DOCN    11868     ; 32
%define K_LCLK    11904     ; Zeile des letzten Mausklicks (Doppelklick)
%define K_CHAN    11906     ; Handle des Kopierpuffers
%define K_CHK     11910     ; 70 Bytes: 0 fehlt, 1 teilweise, 2 vorhanden
%define K_ABC     11918     ;   ab hier A-Z, a-z, 0-9 (Teil von K_CHK)
%define N_CHK     70
%define K_SIZE    11984

; Startblock: Nur der Dokumentteil des AppLaunchBlock wird kopiert
; (ALB_FROM/ALB_LEN), weil der Block selbst dem System gehört und
; nach dem Start nicht mehr gültig sein muss. S_* sind die Lagen
; von Laufwerk, Pfad, Name und Handle in dieser Kopie.
; PRE_MAX begrenzt den Vorschau-Block, CHUNK die Kopierstücke
; (der Puffer hält zwei Stücke für den Vergleich). PAD, LIST_Y und
; ROW_H sind Layoutmaße der Seite; ihre genauen Werte sind von
; Hand gewählt und im Code nicht weiter belegt. FONT_ID ist
; Berkeley für alle Beschriftungen; F_SANS wird nirgends benutzt,
; wofür es vorgesehen war, ist im Code nicht belegt.
; Q_* sind die Fragen an den Benutzer; C_* die RGB-Farben der
; Seite, die AREA_RGB/TEXT_RGB/LINE_RGB an die Kernelaufrufe geben.
; Kopie der Bytes 9Fh..17Eh des AppLaunchBlock (wie GeoManager 1.2 ihn baut)
%define ALB_FROM  0x9f
%define ALB_LEN   0xe0
%define S_DISK    0
%define S_PATH    2
%define S_NAME    0x6a
%define S_HAN     0xfe

%define PRE_MAX   16384     ; Vorschau-Größe höchstens so groß
%define CHUNK     4096      ; Kopieren in Stücken (Puffer 2 * CHUNK)

%define PAD       14
%define LIST_Y    44
%define ROW_H     16
%define FONT_ID   0x0202    ; Berkeley für alle Beschriftungen
%define F_SANS    0x1200

; Fragen
%define Q_NONE    0
%define Q_COPY    1
%define Q_DELETE  2
%define Q_OPEN    3         ; Dateiauswahl zeigen (Start ohne Schrift)

; Farben
%define C_BG      232,238,246
%define C_PANEL   255,255,255
%define C_HEAD    22,62,120
%define C_TEXT    20,20,20
%define C_SOFT    96,104,120
%define C_OK      0,128,40
%define C_BAD     196,30,30
%define C_WARN    200,110,0
%define C_LINE    170,180,196
%define C_SEL     22,62,120

%macro AREA_RGB 3
 mov al,%1
 mov bl,%2
 mov bh,%3
 call area_rgb
%endmacro
%macro TEXT_RGB 3
 mov al,%1
 mov bl,%2
 mov bh,%3
 call text_rgb
%endmacro
%macro LINE_RGB 3
 mov al,%1
 mov bl,%2
 mov bh,%3
 call line_rgb
%endmacro

; Methoden-Tabelle des Prozesses: Lebenslauf, Ansicht, Tasten,
; Menüpunkte Öffnen/Installieren/Drucken/Löschen/Info, Ja-Knopf
; des Fragefensters, Dateiauswahl und Druckname. Die Nummern
; 0C00h ff. müssen zu den Objekten passen, die tools/postbuild.pl
; im Oberflächenblock anlegt; sie sind hier nicht frei wählbar.
G1_METHOD 0x0a01, app_open
G1_METHOD 0x0a03, app_close
G1_METHOD 0x0004, meta_attach
G1_METHOD 0x0057, view_closed
G1_METHOD 0x0049, view_exposed
G1_METHOD 0x007b, kbd_char
G1_METHOD 0x0c00, menu_open
G1_METHOD 0x0c01, menu_install
G1_METHOD 0x0c02, menu_print
G1_METHOD 0x0c03, menu_delete
G1_METHOD 0x0c05, menu_info
G1_METHOD 0x0c07, dlg_ok
G1_METHOD 0x0c09, fs_action
G1_METHOD 0x0259, print_docname

; ======================================================================
; Lebenslauf
; ======================================================================
; Lebenslauf: app_open merkt zuerst den Startblock (Dokument),
; bevor die Oberklasse läuft. app_close gibt über shutdown alle
; eigenen Blöcke frei. view_closed unterscheidet Haupt- und Info-
; Fenster an der Fensterkennung in BP, damit das Schließen des
; Info-Fensters nicht die Hauptansicht für geschlossen erklärt.
app_open:
 push es
 pop ds
 call grab_alb
 mov di,PROCESS_CLASS
 KCALL 489                        ; ObjCallSuperNoLock
 retf

app_close:
 push es
 pop ds
 call shutdown
 xor cx,cx
 retf

meta_attach:
 mov di,PROCESS_CLASS
 KCALL 489
 retf

view_closed:
 cmp bp,[V_WIN]                   ; BP = das geschlossene Fenster
 jne .other
 mov word [V_WIN],0
 jmp .sup
.other:
 mov word [V_INFO],0              ; das Info-Fenster ging zu
.sup:
 mov di,PROCESS_CLASS
 KCALL 489
 retf

; view_exposed: Ist das Info-Fenster offen und kommt die Nachricht
; für ein anderes Fenster, zeichnet info_exposed; sonst ist es die
; Hauptansicht. Beim ersten Mal läuft startup, danach wird mit
; eigenem GState gezeichnet. Eine vorgemerkte Frage (V_ASK ab 100h)
; wird erst nach dem Zeichnen gestellt, damit sie über der fertigen
; Seite steht und nicht vor dem ersten Bild erscheint.
; repaint zeichnet ohne Update-Klammer neu und tut nichts, wenn
; kein Hauptfenster offen ist; get_bounds stellt den Ursprung auf
; die sichtbare Ecke und merkt Fenstergröße und Ursprung.
view_exposed:
 cmp word [V_INFO],0              ; Info-Fenster offen und nicht die Hauptansicht?
 je .main
 cmp word [V_WIN],0
 je .main
 cmp cx,[V_WIN]
 je .main
 jmp info_exposed
.main:
 mov [V_WIN],cx
 TRACE 'exposed'
 push cx
 cmp word [V_INIT],0
 jne .ready
 call startup
.ready:
 pop di
 KCALL 211                        ; GrCreateState
 KCALL 446                        ; GrBeginUpdate
 call get_bounds
 call paint
 KCALL 447                        ; GrEndUpdate
 KCALL 212                        ; GrDestroyState
 cmp word [V_BSEG],0
 je .r
 cmp word [V_ASK],0x100           ; Frage nach dem Start: jetzt stellen
 jb .r
 mov ax,[V_ASK]
 sub ax,0x100
 mov [V_ASK],ax
 call open_ask
.r:
 retf

repaint:
 TRACE 'repaint'
 mov di,[V_WIN]
 or di,di
 jz .no
 KCALL 211
 call get_bounds
 call paint
 KCALL 212
.no:
 ret

; DI = GState: Fenstergröße nach V_FW/V_FH, Zeichnen ab der sichtbaren Ecke
get_bounds:
 push di
 KCALL 440                        ; GrGetWinBounds -> AX,BX,CX,DX
 pop di
 mov [V_OX],ax
 mov [V_OY],bx
 push ax
 push bx
 push cx
 push dx
 mov si,ax
 or si,bx
 jz .not
 mov dx,ax
 xor cx,cx
 xor ax,ax
 push di
 KCALL 310                        ; GrApplyTranslation
 pop di
.not:
 pop dx
 pop cx
 pop bx
 pop ax
 sub cx,ax
 sub dx,bx
 inc cx
 inc dx
 mov [V_FW],cx
 mov [V_FH],dx
 ret

; startup: Arbeitsblock holen (genullt und gesperrt), FONT-Ordner
; finden, Druckbereich setzen und dann entweder das mitgegebene
; Dokument laden oder die Dateiauswahl als erste Frage vormerken.
; Ohne Speicher bleibt V_BSEG null; paint und ready prüfen das,
; statt mit einem ungültigen Block weiterzuarbeiten.
; shutdown gibt Vorschau-, Arbeits- und Startblock frei und setzt
; die Merker zurück, damit ein zweiter Start sauber beginnt.
startup:
 mov word [V_INIT],1
%ifdef TRACE_ON
 call trace_reset
%endif
 TRACE 'startup'
 mov word [V_MODE],2
 mov ax,K_SIZE
 mov cx,0xc000                    ; genullt und gesperrt
 KCALL 0                          ; MemAlloc -> BX Handle, AX Segment
 jc .nomem
 mov [V_BHAN],bx
 mov [V_BSEG],ax
 mov word [V_GHAN],0
 mov word [V_GSEG],0
 call get_fontdir
 TRACE 'fontdir'
 call set_print_range
 TRACE 'printrange'
 mov word [V_INFO],0
 call open_launch                 ; per Doppelklick gestartet?
 or ax,ax
 jnz .r
 mov word [V_ASK],0x100+Q_OPEN    ; sonst: gleich die Dateiauswahl (in FONT)
.r:
 ret
.nomem:
 mov word [V_BSEG],0
 ret

shutdown:
 call free_preview
.ng:
 mov bx,[V_BHAN]
 or bx,bx
 jz .nb
 KCALL 2                          ; MemFree
 mov word [V_BHAN],0
 mov word [V_BSEG],0
.nb:
 mov bx,[V_ALB]
 or bx,bx
 jz .na
 push ds
 mov ds,bx
 mov bx,[S_HAN]
 pop ds
 KCALL 2
 mov word [V_ALB],0
.na:
 mov word [V_INIT],0
 ret

; ======================================================================
; Start mit Dokument (Doppelklick im GeoManager): wie GeoMaler 0.6
; ======================================================================
; Kopie der Bytes 9Fh..17Eh des AppLaunchBlock (wie GeoManager 1.2 ihn baut)

; DX = AppLaunchBlock: den Dokumentteil merken
; Startblock sichern: Nur ein gültiger, paragraphenbündiger Block
; wird gesperrt, sein Dokumentteil in einen eigenen Block kopiert
; und das Original wieder entsperrt. Das Handle der Kopie steht in
; S_HAN, damit shutdown sie freigeben kann. Register und Segmente
; bleiben erhalten, weil app_open danach die Oberklasse aufruft.
grab_alb:
 push ax
 push bx
 push cx
 push dx
 push si
 push di
 push es
 push ds
 or dx,dx
 jz .r
 test dl,0x0f
 jnz .r
 cmp word [V_ALB],0
 jne .r
 mov bx,dx
 KCALL 5                          ; MemLock
 jc .r
 push bx
 push ax
 mov ax,0x100
 mov cx,0xc000
 KCALL 0                          ; MemAlloc (genullt, gesperrt)
 pop si
 jc .un
 mov [V_ALB],ax
 mov es,ax
 mov [es:S_HAN],bx
 mov ds,si
 mov si,ALB_FROM
 xor di,di
 mov cx,ALB_LEN
 rep movsb
.un:
 pop bx
 KCALL 6                          ; MemUnlock
.r:
 pop ds
 pop es
 pop di
 pop si
 pop dx
 pop cx
 pop bx
 pop ax
 ret

; -> AX = 1 wenn ein Dokument mitkam (geladen oder Fehler gemeldet)
; Dokument öffnen: Der GeoManager liefert Name, Ordner und Laufwerk
; nicht immer in derselben Form. Darum werden der Reihe nach
; versucht: ganzer Pfad im Namen (split_launch), Ordner mit
; führendem Schrägstrich, Ordner wie geliefert und nur der Name im
; aktuellen Ordner. Erster Erfolg gewinnt. Scheitert alles, zeigt
; die Meldung den gelieferten Pfad und die Dateiauswahl geht auf,
; statt still eine leere Seite zu zeigen. Rückgabe AX sagt startup,
; ob ein Dokument da war; ohne Dokument geht die Auswahl gleich auf.
open_launch:
 mov ax,[V_ALB]
 or ax,ax
 jnz .have
 ret
.have:
 push ds
 mov ds,ax
 cmp byte [S_NAME],0
 pop ds
 jne .doc
 xor ax,ax
 ret
.doc:
 ; Name
 mov es,[V_BSEG]
 push ds
 mov ds,[V_ALB]
 mov si,S_NAME
 mov di,K_NAME
 mov cx,13
.n:
 lodsb
 stosb
 or al,al
 jz .nd
 loop .n
 mov byte [es:di],0
.nd:
 mov ax,[S_DISK]
 pop ds
 mov [es:K_LDISK],ax
 ; 0. steht im Namen ein ganzer Pfad (GeoManager in anderen Ordnern)?
 call split_launch
 jc .nosplit
 call load_font
 jnc .ok
.nosplit:
 ; Name wieder kurz
 mov es,[V_BSEG]
 push ds
 mov ds,[V_ALB]
 mov si,S_NAME
 mov di,K_NAME
 mov cx,13
.n2:
 lodsb
 stosb
 or al,al
 jz .n3
 loop .n2
 mov byte [es:di],0
.n3:
 pop ds
 ; 1. "\" + Ordner
 mov bx,1
 call launch_path
 call load_font
 jnc .ok
 ; 2. Ordner wie geliefert
 xor bx,bx
 call launch_path
 call load_font
 jnc .ok
 ; 3. nur der Name (GeoManager hat den Ordner gesetzt)
 mov es,[V_BSEG]
 mov byte [es:K_LPATH],0
 call load_font
 jnc .ok
 ; nicht geöffnet: zeigen, was ankam
 mov es,[V_BSEG]
 mov di,K_MSG
 mov si,s_lfail
 call copy_cs
 push ds
 mov ds,[V_ALB]
 mov si,S_PATH
 call cat_ds
 mov al,'\'
 stosb
 mov si,S_NAME
 call cat_ds
 pop ds
 mov byte [es:di],0
 mov word [es:K_MSGC],1
 mov word [V_ASK],0x100+Q_OPEN
.ok:
 mov ax,1
 ret

; S_NAME enthält "\": Ordner nach K_LPATH, letzter Teil nach K_NAME
; -> CF = kein Pfad im Namen
split_launch:
 mov es,[V_BSEG]
 push ds
 mov ds,[V_ALB]
 ; letztes "\" suchen
 mov si,S_NAME
 xor bx,bx
.f:
 mov al,[si]
 or al,al
 jz .fe
 cmp al,'\'
 jne .fn
 mov bx,si
.fn:
 inc si
 cmp si,S_NAME+0x70
 jb .f
.fe:
 or bx,bx
 jnz .have
 pop ds
 stc
 ret
.have:
 ; Ordner: S_NAME .. BX (ohne das letzte "\", aber mindestens "\")
 mov si,S_NAME
 mov di,K_LPATH
.d:
 cmp si,bx
 jae .de
 lodsb
 stosb
 cmp di,K_LPATH+126
 jb .d
.de:
 cmp di,K_LPATH
 jne .dz
 mov al,'\'
 stosb
.dz:
 mov byte [es:di],0
 ; Name
 lea si,[bx+1]
 mov di,K_NAME
 mov cx,13
.nm:
 lodsb
 stosb
 or al,al
 jz .ne
 loop .nm
 mov byte [es:di],0
.ne:
 pop ds
 clc
 ret

; K_LPATH aus dem Startblock, BX = 1: mit führendem "\"
launch_path:
 mov es,[V_BSEG]
 mov di,K_LPATH
 push ds
 mov ds,[V_ALB]
 or bx,bx
 jz .p
 cmp byte [S_PATH],'\'
 je .p
 mov al,'\'
 stosb
.p:
 mov si,S_PATH
 call cat_ds
 pop ds
 mov byte [es:di],0
 ret

%ifdef ENGLISH
s_lfail: db 'The file could not be opened: ',0
%else
s_lfail: db 'Die Datei lie',0xa7,' sich nicht ',0x9a,'ffnen: ',0
%endif

; ======================================================================
; kleine Hilfen
; ======================================================================
; CS:SI -> ES:DI (ohne Ende)
; Kleine Hilfen: Zeichenketten aus Code-, Daten- oder Arbeitsblock
; an ES:DI anhängen (ohne Abschlussnull, die setzt der Aufrufer),
; Zahlen dezimal, 32-Bit mit Tausendertrennern je nach Sprache und
; Hexadezimal vierstellig ausgeben. streq_es vergleicht Pfade und
; Namen ohne Rücksicht auf Groß-/Kleinschreibung, wie DOS es tut.
; set_msg/add_msg/add_code bauen die Meldungszeile mit Farbe
; (grün gut, rot Fehler, blau Hinweis) und Fehlercode in Klammern.
; Diese Hilfen kennen keine Puffergrenzen; die Aufrufer halten die
; Texte kurz genug oder begrenzen selbst (cat_es_lim in paint.inc).
copy_cs:
 mov al,[cs:si]
 or al,al
 jz .d
 mov [es:di],al
 inc si
 inc di
 jmp copy_cs
.d:
 ret
; DS:SI -> ES:DI (ohne Ende)
cat_ds:
 lodsb
 or al,al
 jz .d
 stosb
 jmp cat_ds
.d:
 ret
; ES:SI -> ES:DI (ohne Ende)
cat_es:
 mov al,[es:si]
 or al,al
 jz .d
 mov [es:di],al
 inc si
 inc di
 jmp cat_es
.d:
 ret

; AX vorzeichenlos -> dezimal an ES:DI
put_num:
 push bx
 push cx
 push dx
 mov cx,10
 xor bx,bx
.div:
 xor dx,dx
 div cx
 push dx
 inc bx
 or ax,ax
 jnz .div
.out:
 pop ax
 add al,'0'
 mov [es:di],al
 inc di
 dec bx
 jnz .out
 pop dx
 pop cx
 pop bx
 ret

; DX:AX -> dezimal mit Tausenderpunkten an ES:DI
put_n32:
 push bx
 push cx
 push si
 xor si,si                        ; Zahl der Ziffern
 mov cx,10
.d:
 mov bx,ax                        ; DX:AX / 10
 mov ax,dx
 xor dx,dx
 div cx
 xchg ax,bx
 div cx
 push dx                          ; Rest
 mov dx,bx
 inc si
 mov bx,ax
 or bx,dx
 jnz .d
 mov cx,si
.o:
 pop ax
 add al,'0'
 mov [es:di],al
 inc di
 dec cx
 jz .e
 mov ax,cx
 mov bl,3
 div bl
 or ah,ah
 jnz .o
%ifdef ENGLISH
 mov byte [es:di],','             ; 10,039
%else
 mov byte [es:di],'.'             ; 10.039
%endif
 inc di
 jmp .o
.e:
 pop si
 pop cx
 pop bx
 ret

; AX -> vier Hexziffern an ES:DI
put_hex4:
 push cx
 mov cx,4
.l:
 push cx
 mov cl,4
 rol ax,cl
 pop cx
 push ax
 and al,15
 add al,'0'
 cmp al,'9'
 jbe .s
 add al,7
.s:
 mov [es:di],al
 inc di
 pop ax
 loop .l
 pop cx
 ret

; ES:SI und ES:DI ohne Rücksicht auf Groß/klein vergleichen -> ZF
streq_es:
 push si
 push di
.l:
 mov al,[es:si]
 mov ah,[es:di]
 call upper2
 cmp al,ah
 jne .r
 or al,al
 jz .r
 inc si
 inc di
 jmp .l
.r:
 pop di
 pop si
 ret
upper2:
 cmp al,'a'
 jb .a
 cmp al,'z'
 ja .a
 sub al,0x20
.a:
 cmp ah,'a'
 jb .b
 cmp ah,'z'
 ja .b
 sub ah,0x20
.b:
 ret

; Meldung CS:SI setzen, AX = Farbe (0 grün, 1 rot, 2 blau)
set_msg:
 mov es,[V_BSEG]
 mov [es:K_MSGC],ax
 mov di,K_MSG
 call copy_cs
 mov byte [es:di],0
 ret
; an die Meldung CS:SI anhängen
add_msg:
 mov es,[V_BSEG]
 mov di,K_MSG
.e:
 cmp byte [es:di],0
 je .c
 inc di
 jmp .e
.c:
 call copy_cs
 mov byte [es:di],0
 ret
; an die Meldung den Fehlercode AX anhängen
add_code:
 push ax
 mov si,s_code
 call add_msg
 pop ax
 mov es,[V_BSEG]
 mov di,K_MSG
.e:
 cmp byte [es:di],0
 je .c
 inc di
 jmp .e
.c:
 call put_num
 mov byte [es:di],')'
 mov byte [es:di+1],0
 ret
%ifdef ENGLISH
s_code: db ' (error ',0
%else
s_code: db ' (Fehler ',0
%endif

; Die Include-Dateien in der Reihenfolge des Ablaufs: erst Schrift
; lesen und prüfen, dann Dateioperationen, Zeichnen und Probe,
; Eingaben, Frage, Dateiauswahl, Info und Druck. Danach Spur-
; hilfe (nur Testfassung), Berkeley-Breiten und Logo (erzeugt).
%include "font.inc"
%include "fileops.inc"
%include "paint.inc"
%include "glyph.inc"
%include "input.inc"
%include "dialog.inc"
%include "opendlg.inc"
%include "info.inc"
%include "print.inc"

%include "trace.inc"
%include "berkwidth.inc"
%include "logo.inc"

G1_FINISH
