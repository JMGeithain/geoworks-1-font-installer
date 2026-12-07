#!/usr/bin/env python3
# src/*.nasm, src/*.inc (UTF-8) -> app/ in the GEOS 1 character set (Mac Roman)
# and app-en/ for the English edition (same source with ENGLISH defined,
# FNTINSEN.GEO, token FNTE, long name "Font Installer")
import glob, os, json
here = os.path.dirname(os.path.abspath(__file__))
src = os.path.join(here, '..', 'src')
app, app_en = os.path.join(here, '..', 'app'), os.path.join(here, '..', 'app-en')
os.makedirs(app_en, exist_ok=True)
for p in sorted(glob.glob(os.path.join(src, '*.nasm')) + glob.glob(os.path.join(src, '*.inc'))):
    data = open(p, encoding='utf-8').read().encode('mac_roman')
    name = os.path.basename(p)
    open(os.path.join(app, name), 'wb').write(data)
    if name == 'fntinst.nasm':
        open(os.path.join(app_en, 'fntinsen.nasm'), 'wb').write(b'%define ENGLISH 1\n' + data)
    else:
        open(os.path.join(app_en, name), 'wb').write(data)
pj = json.load(open(os.path.join(app, 'project.json')))
pj.update(name='fntinsen', long_name='Font Installer', token='FNTE',
          sources=[{'language': 'nasm', 'path': 'fntinsen.nasm'}])
json.dump(pj, open(os.path.join(app_en, 'project.json'), 'w'), indent=2)
