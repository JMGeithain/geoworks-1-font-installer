; SPDX-License-Identifier: Apache-2.0
; Font-Installer: "Schriftdatei zum Öffnen wählen" - die echte Dateiauswahl
; von GeoWorks (GenFileSelector, UI-Klasse 99), übernommen aus dem
; PDF-Betrachter 1.0 (dort aus dem Viewer von GeoWorks abgeschaut).
; tools/postbuild.pl baut im Oberflächenblock:
;   GenSummons OD_DLG
;     GenGlyph "Schriftdatei zum Öffnen wählen"
;     GenFileSelector OD_FS (Maske *.FNT, Ordner, DOS-Dateien)
;     Knopfleiste: "Öffnen" (Vorgabe) und "Abbruch" (ESC)
; Auswahl und Öffnen-Knopf schicken 0x0C09 an den Prozess:
;   - vom Knopf: CX:DX = der Knopf (Block, Chunk OD_OPEN)
;     -> aktuellen Eintrag erfragen (0x4200, CX = 0 -> BP Merkmale) und
;        "öffnen" (0x421A, CX = Merkmale AND 0x7FF): ein Ordner wird
;        betreten, eine Datei kommt wie unten zurück
;   - von der Auswahl: BP = Merkmale; 0x2000 = geöffnet (Doppelklick oder
;     Knopf), 0xC000 = keine Datei (Ordner, Laufwerk), 0x1000 = leer
;     -> 0x4202 Pfad (104 Bytes, BP = Laufwerk), 0x4200 Name (36 Bytes),
;        Dialog schließen (0x419B), 0x0C09 mit CX = DX = 0xFFFF an uns
;        selbst in die Warteschlange
;   - CX = DX = 0xFFFF: Schrift laden und zeigen
; 0x4203 = Pfad setzen: CX:DX Pfad, BP Laufwerk

%define OD_DLG    0xB8      ; GenSummons (Chunks: tools/postbuild.pl)
%define OD_FS     0xC0      ; GenFileSelector
%define OD_OPEN   0xC8      ; Knopf "Öffnen"

; BX = Oberflächenblock
; Echte Dateiauswahl von GeoWorks: od_obj holt den Oberflächen-
; block, od_fscall schickt Nachrichten an die Auswahl und bekommt
; Werte zurück. open_dialog beginnt im Ordner der gezeigten Schrift
; oder in FONT. fs_action unterscheidet drei Absender: den Öffnen-
; Knopf (aktuellen Eintrag erfragen und öffnen lassen), die Auswahl
; selbst (Ordner und Laufwerk werden betreten, eine Datei wird mit
; Pfad und Name übernommen) und die eigene Warteschlange-Nachricht,
; mit der erst nach dem Schließen des Dialogs geladen wird, weil
; die Auswahl sonst noch auf diesen Handler warten könnte.
; Name und Pfad werden begrenzt kopiert und abgeschlossen, damit
; lange Einträge K_NAME und K_LPATH nicht sprengen.
od_obj:
 push ax
 mov bx,UI_RES
 KCALL 150                        ; GeodeGetResourceHandle
 pop ax
 ret

; Nachricht AX an die Dateiauswahl (call): CX DX BP hin -> CX DX BP zurück
od_fscall:
 push si
 push di
 push bx
 push ax
 push cx
 push dx
 call od_obj
 pop dx
 pop cx
 pop ax
 mov si,OD_FS
 mov di,0x8080                    ; call, DS anpassen
 KCALL 169
 pop bx
 pop di
 pop si
 ret

; Dialog öffnen: beginnt im Ordner der gezeigten Schrift, sonst in FONT
open_dialog:
 push bp
 mov es,[V_BSEG]
 mov dx,K_FDIR
 mov bp,[es:K_FDISK]
 cmp word [es:K_HAVE],0
 je .set
 mov dx,K_CDIR
 mov bp,[es:K_CDISK]
.set:
 mov cx,[V_BSEG]
 mov ax,0x4203                    ; Pfad setzen
 call od_fscall
 pop bp
 push bx
 push si
 push di
 call od_obj
 mov si,OD_DLG
 mov ax,0x4197                    ; MSG_GEN_INTERACTION_INITIATE
 xor di,di                        ; senden
 KCALL 169
 pop di
 pop si
 pop bx
 ret

; Methode 0x0C09
fs_action:
 call ready
 jc .r
 cmp cx,0xffff                    ; von uns selbst: jetzt laden
 jne .notq
 cmp dx,0xffff
 jne .notq
 jmp .doopen
.notq:
 push cx
 push dx
 call od_obj
 pop dx
 pop cx
 cmp cx,bx                        ; vom Knopf "Öffnen"?
 jne .fromfs
 cmp dx,OD_OPEN
 jne .fromfs
 xor cx,cx
 mov ax,0x4200                    ; aktueller Eintrag -> BP Merkmale
 call od_fscall
 test bp,0x1000                   ; Ordner ist leer
 jnz .r
 mov cx,bp
 and ch,0x07
 mov ax,0x421a                    ; öffnen (Ordner: hinein; Datei: zurück hierher)
 call od_fscall
.r:
 retf
.fromfs:
 test bp,0x2000                   ; geöffnet?
 jz .r
 test bp,0xc000                   ; Ordner oder Laufwerk: die Auswahl geht dorthin
 jnz .r
 ; Ordner und Laufwerk
 mov ax,0x4202
 mov cx,[V_BSEG]
 mov dx,K_LPATH
 call od_fscall
 mov es,[V_BSEG]
 mov [es:K_LDISK],bp
 mov byte [es:K_LPATH+104],0
 ; Name des Eintrags (36 Bytes)
 sub sp,40
 mov ax,0x4200
 mov cx,ss
 mov dx,sp
 call od_fscall
 mov si,sp
 mov byte [ss:si+36],0
 mov es,[V_BSEG]
 mov di,K_NAME
 mov cx,13
.cn:
 mov al,[ss:si]
 mov [es:di],al
 or al,al
 jz .ce
 inc si
 inc di
 loop .cn
 mov byte [es:di],0
.ce:
 add sp,40
 ; Dialog schließen, dann aus der eigenen Warteschlange laden: die
 ; Auswahl wartet womöglich noch auf diesen Handler
 call od_obj
 mov si,OD_DLG
 mov ax,0x419b                    ; schließen (wie der Viewer)
 xor di,di
 KCALL 169
 KCALL 149                        ; GeodeGetProcessHandle -> BX
 mov ax,0x0c09
 mov cx,0xffff
 mov dx,0xffff
 mov di,0x4000                    ; in die Warteschlange
 KCALL 169
 retf
.doopen:
 mov es,[V_BSEG]
 mov byte [es:K_MSG],0
 call load_font                   ; Fehler: Meldung auf der Seite
 call after_action
 retf
