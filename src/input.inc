; SPDX-License-Identifier: Apache-2.0
; Font-Installer: Tasten, Menüs und Knöpfe.

; neu zeichnen und eine anstehende Frage stellen
; Eingaben: Menüs, Knöpfe und Tasten ändern nur den Zustand und
; lassen danach neu zeichnen. after_action stellt zusätzlich eine
; vorgemerkte Frage, sobald die Seite steht. ready schützt alle
; Eingaben, solange Start oder Arbeitsblock fehlen.
; Tasten: O öffnen, I installieren, L löschen (englisch D), Entf
; löscht, ESC schließt das Info-Fenster. Loslassen und Umschalt-
; taste zählen nicht; alles andere geht an die Oberklasse weiter.
after_action:
 TRACE 'after_action'
 call repaint
 cmp word [V_ASK],0x100
 jb .r
 sub word [V_ASK],0x100
 TRACE 'open_ask'
 call open_ask
.r:
 ret

ready:                            ; -> CF = noch nicht bereit
 cmp word [V_INIT],0
 je .no
 cmp word [V_BSEG],0
 je .no
 clc
 ret
.no:
 stc
 ret

; ---- Menüs und Knöpfe (Ausgabe: unser Prozess) ----
; Datei > Öffnen…: die echte Dateiauswahl von GeoWorks
menu_open:
 call ready
 jc .r
 call open_dialog
.r:
 retf

menu_install:
 call ready
 jc .r
 call want_install
 call repaint
.r:
 retf

menu_delete:
 call ready
 jc .r
 call want_delete
 call repaint
.r:
 retf

; ---- Tastatur (Hauptansicht oder Info-Fenster) ----
kbd_char:
 test dl,0x81                     ; Loslassen / Umschalttaste
 jnz .pass
 call ready
 jc .pass
 cmp word [V_INFO],0              ; ESC schließt ein offenes Info-Fenster
 je .page
 cmp cl,0x1b
 jne .page
 call close_info
 retf
.page:
 mov al,cl
 cmp ch,0
 je .ascii
 cmp al,0x9a                      ; Entf
 je .del
 jmp .pass
.ascii:
 or al,0x20
 cmp al,'o'
 je .open
 cmp al,'i'
 je .inst
%ifdef ENGLISH
 cmp al,'d'                       ; D = delete
%else
 cmp al,'l'                       ; L = löschen
%endif
 je .del
 jmp .pass
.open:
 call open_dialog
 retf
.inst:
 call want_install
 call repaint
 retf
.del:
 call want_delete
 call repaint
 retf
.pass:
 mov di,PROCESS_CLASS
 KCALL 489
 retf
