#!/bin/sh
# Baut mit dem SDK pcgeos-1-sdk-v2 beide Ausgaben:
#   out/FNTINST.GEO   deutsch  (Font-Installer, Token FNTI)
#   out/FNTINSEN.GEO  englisch (Font Installer, Token FNTE; app-en/ mit ENGLISH)
# Aufruf: SDK=/pfad/zu/pcgeos-1-sdk-v2 ./build.sh
set -e
cd "$(dirname "$0")"
HERE=$(pwd)
SDK=${SDK:-$HERE/../pcgeos-1-sdk-v2}
export SDK
python3 tools/mkroman.py
(cd icon && python3 make_icon.py && python3 build_monikers.py >/dev/null)
mkdir -p out
# deutsch
python3 tools/gen_helptext.py help_de.txt help 'Font-Installer – Hilfe' 5a 5e >/dev/null
(cd "$SDK" && perl sdk.pl build --project "$HERE/app" >/dev/null)
perl tools/postbuild.pl "$SDK/build/fntinst/fntinst.geo" out/FNTINST.GEO icon 620 460 de
# english
python3 tools/gen_helptext.py help_en.txt help 'Font Installer – Help' 5a 5e >/dev/null
(cd "$SDK" && perl sdk.pl build --project "$HERE/app-en" >/dev/null)
perl tools/postbuild.pl "$SDK/build/fntinsen/fntinsen.geo" out/FNTINSEN.GEO icon 620 460 en
