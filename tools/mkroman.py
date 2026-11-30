#!/usr/bin/env python3
# src/*.nasm, src/*.inc (UTF-8) -> app/ in the GEOS 1 character set (Mac Roman)
import glob, os
here = os.path.dirname(os.path.abspath(__file__))
src, app = os.path.join(here, '..', 'src'), os.path.join(here, '..', 'app')
for p in sorted(glob.glob(os.path.join(src, '*.nasm')) + glob.glob(os.path.join(src, '*.inc'))):
    text = open(p, encoding='utf-8').read()
    open(os.path.join(app, os.path.basename(p)), 'wb').write(text.encode('mac_roman'))
