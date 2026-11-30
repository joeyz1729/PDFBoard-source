"""Rebuild the bundled derivatives. Requires fonttools==4.60.1 in a local venv.

Usage: python prepare-cjk-fonts.py SOURCE_DIRECTORY NEW_OUTPUT_DIRECTORY
Download the two pinned upstream VF files listed in resources/cjk-fonts/SOURCE.md.
No network, system installation, or source-file mutation is performed here.
"""
from pathlib import Path
import hashlib
import json
import sys
import fontTools
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont

assert fontTools.__version__ == '4.60.1', 'Use the recorded fontTools version'
source, output = map(Path, sys.argv[1:])
output.mkdir(parents=True, exist_ok=False)
expected = {
    'Sans': 'd68bafcb48a2707749396aa12bbbd833cb70401f3a9a689fd2902c7e0d295964',
    'Serif': '5326cfb097e3ab26fcb39329752b5c0a439bf8d5c4649520e4b492939c352a09',
}
records = []
for family, digest in expected.items():
    src = source / f'Noto{family}SC-VF.ttf'
    assert hashlib.sha256(src.read_bytes()).hexdigest() == digest
    font = instantiateVariableFont(TTFont(src, recalcTimestamp=False), {'wght': 400}, inplace=True)
    name = f'PDFBoardCJK{family}'
    for nid, value in {1: name, 2: 'Regular', 3: name+'-Regular-20261117',
                       4: name+' Regular', 6: name+'-Regular', 16: name, 17: 'Regular'}.items():
        font['name'].removeNames(nameID=nid)
        font['name'].setName(value, nid, 3, 1, 0x409)
    dst = output / (name+'.ttf')
    font.save(dst)
    records.append({'File': dst.name, 'SHA256': hashlib.sha256(dst.read_bytes()).hexdigest().upper(),
                    'Bytes': dst.stat().st_size, 'SourceFile': src.name, 'SourceSHA256': digest,
                    'Glyphs': len(font.getBestCmap()), 'Weight': 400})
(output/'manifest.json').write_text(json.dumps({
    'Project': 'notofonts/noto-cjk', 'Commit': 'f8d157532fbfaeda587e826d4cd5b21a49186f7c',
    'License': 'OFL-1.1', 'Modified': True,
    'Modification': 'fontTools 4.60.1 static weight 400 instance; renamed PDFBoardCJK family; no subsetting',
    'Fonts': records}, indent=2), encoding='utf8')
