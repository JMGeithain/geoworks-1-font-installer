#!/bin/sh
# Baut FNTINST.GEO (Font-Installer) mit dem SDK pcgeos-1-sdk-v2. Aufruf:
#   SDK=/pfad/zu/pcgeos-1-sdk-v2 ./build.sh        -> out/FNTINST.GEO
set -e
cd "$(dirname "$0")"
HERE=$(pwd)
SDK=${SDK:-$HERE/../pcgeos-1-sdk-v2}
export SDK
python3 tools/gen_helptext.py help_de.txt help 'Font-Installer – Hilfe' 5a 5e >/dev/null
python3 tools/gen_helptext.py info_de.txt info 'Über den Font-Installer' 7e 82 >/dev/null
python3 tools/mkroman.py
(cd icon && python3 make_icon.py && python3 build_monikers.py >/dev/null)
(cd "$SDK" && perl sdk.pl build --project "$HERE/app" >/dev/null)
mkdir -p out
perl tools/postbuild.pl "$SDK/build/fntinst/fntinst.geo" out/FNTINST.GEO icon 620 460
