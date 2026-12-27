#!/usr/bin/env python3
"""Zabalí soubory appky a pc/www do jednoho souboru: zabal.py výstup"""
import os, struct, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
f = {}
for d in ('app/src/main/assets', 'pc/www'):
    for p, _, n in os.walk(os.path.join(R, d)):
        for x in n: k = os.path.relpath(os.path.join(p, x), os.path.join(R, d)); f[k] = open(os.path.join(p, x), 'rb').read()
o = b'STU1' + struct.pack('<I', len(f)) + b''.join(struct.pack('<H', len(k.encode())) + k.encode() + struct.pack('<I', len(v)) for k, v in f.items()) + b''.join(f.values())
open(sys.argv[1], 'wb').write(o); print(len(f), 'souborů', len(o))
