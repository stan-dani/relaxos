#!/usr/bin/env python3
"""Wraps src/hal/sticky/app_page.html (the setup app) into app_page.h for the firmware.
Run after editing the HTML: python3 tools/embed_app_page.py"""
import os
here = os.path.join(os.path.dirname(__file__), '..', 'src', 'hal', 'sticky')
html = open(os.path.join(here, 'app_page.html'), encoding='utf-8').read()
assert ')HTML"' not in html
open(os.path.join(here, 'app_page.h'), 'w', encoding='utf-8').write(
    '// The setup app (served at / by the Sticky). Generated from app_page.html by tools/embed_app_page.py.\n'
    '#pragma once\n#if defined(ARDUINO)\n#include <pgmspace.h>\n'
    'static const char kAppPage[] PROGMEM = R"HTML(' + html + ')HTML";\n#endif\n')
print('app_page.h:', len(html), 'bytes')
