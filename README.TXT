FONT INSTALLER 1.6 - view, check, install and delete fonts for GeoWorks 1
=========================================================================
English edition (FNTINSEN.GEO) for GeoWorks Ensemble 1.2. Model: the
"Font Viewer" (FONTVIEW.GEO) of PC/GEOS 2 and FreeGEOS. The German
edition is FNTINST.GEO (see LIESMICH.TXT).

INSTALLATION
  1. Exit GeoWorks.
  2. Copy FNTINSEN.GEO to GEOWORKS\WORLD.
  3. To open .FNT files with a double-click in GeoManager, add to
     GEOWORKS\GEOS.INI:
       [fileManager]
       filenameTokens = {
       *.FNT = "FNTE",0,"FNTE",0
       }
     (If the section exists, only add the *.FNT line. Use "FNTI" instead
     of "FNTE" for the German edition.)
  4. Start GeoWorks and open "Font Installer" in GeoManager.

WHAT THE PROGRAM DOES
  - shows a font file: name, file, size, font ID, kind (bitmap / outline
    Nimbus / printer font) and point sizes
  - checks the characters Ae Oe Ue ae oe ue ss and the Euro sign, plus all
    upper and lower case letters and digits. In the GEOS character set the
    Euro sign has the place DBh, where the general currency sign (circle
    with four strokes) used to be; the program checks the shape.
  - main task: is the file in GEOWORKS\FONT?
      no  -> asks right away whether to copy it there (warns if another
             version with the same name is there or the font ID is used)
      yes -> asks right away whether to delete it there (not for the
             system fonts Berkeley, Bison, URW Roman, URW Sans, URW Mono,
             LED and the printer fonts)
    GeoWorks reads the fonts at start-up: restart GeoWorks after copying
    or deleting.
  - font sample in several sizes, on the right the character DBh in large
  - File > Print...: sample sheet with all details and a character table
  - Help window and "About Font Installer" with logo

OPERATION
  Buttons:    Open..., Install..., Delete..., Help, Info
  File menu:  Open..., Install..., Delete..., About Font Installer, Print...
  Keys:       O open, I install, D or Del delete
  Open:       the GeoWorks file selector (*.FNT); double-click or Open
              loads the font, Cancel/Esc closes
  Esc:        closes file selector, question (= No), help and About
  Started without a file, the program shows the file selector in
  GEOWORKS\FONT.
  On a German GeoWorks the menus of the system (Datei, Drucken,
  Verlassen) stay German.

Copyright 2026 Johannes Moeller - Apache License 2.0
