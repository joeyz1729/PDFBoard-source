"""Collect named non-bundled PE imports for an actual-OS export probe.

This inventory includes delay imports reported by dumpbin. It does not find APIs
looked up dynamically; a clean export result is not a compatibility verdict.
"""
import argparse
import json
from pathlib import Path
import re
import subprocess
import struct

parser = argparse.ArgumentParser()
parser.add_argument('runtime', type=Path)
parser.add_argument('--dumpbin', type=Path, required=True)
parser.add_argument('--output', type=Path, required=True)
args = parser.parse_args()
if args.output.exists():
    parser.error('Use a new evidence directory.')
binaries = sorted(p for p in args.runtime.rglob('*')
                  if p.suffix.lower() in ('.dll', '.exe') and 'support' not in [s.lower() for s in p.parts])
bundled = {p.name.lower() for p in binaries}
imports = {}
unparsed = []
other_architectures = []
for binary in binaries:
    with binary.open('rb') as stream:
        stream.seek(0x3c)
        pe_offset = struct.unpack('<I', stream.read(4))[0]
        stream.seek(pe_offset)
        if stream.read(4) != b'PE\0\0':
            raise SystemExit(f'Invalid PE signature: {binary}')
        machine = struct.unpack('<H', stream.read(2))[0]
    if machine != 0x8664:
        other_architectures.append({'binary': binary.relative_to(args.runtime).as_posix(), 'machine': hex(machine)})
        continue
    result = subprocess.run([str(args.dumpbin), '/imports', str(binary)],
                            capture_output=True, check=True)
    dll = None
    for line in result.stdout.decode('utf-8', errors='replace').splitlines():
        if line.strip() == 'Summary':
            dll = None
        library = re.fullmatch(r'\s{4}([\w.-]+\.(?:dll|drv|cpl))\s*', line, re.I)
        if library:
            dll = library[1].lower()
            continue
        if not dll or dll in bundled:
            continue
        symbol = re.fullmatch(r'\s{20,}[0-9A-Fa-f]+\s+([A-Za-z_?@$][^\s]*)\s*', line)
        if symbol and symbol[1] == 'Characteristics':
            continue
        if symbol:
            key = (dll, symbol[1])
            imports.setdefault(key, set()).add(binary.relative_to(args.runtime).as_posix())
        elif 'Ordinal' in line:
            unparsed.append({'binary': str(binary.relative_to(args.runtime)), 'line': line.strip()})
if not imports:
    raise SystemExit('No imports parsed; refusing an empty success.')
args.output.mkdir(parents=True)
(args.output/'system-imports.txt').write_text(''.join(f'{dll} {symbol}\n' for dll, symbol in sorted(imports)), encoding='ascii')
(args.output/'inventory.json').write_text(json.dumps({
    'scope': 'Static named non-bundled imports; dynamic lookups and ordinal imports require separate checks',
    'binaries': len(binaries), 'uniqueImports': len(imports), 'ordinalRows': unparsed,
    'excludedNonX64': other_architectures,
    'imports': [{'dll': dll, 'symbol': symbol, 'usedBy': sorted(users)} for (dll, symbol), users in sorted(imports.items())]
}, indent=2), encoding='utf-8')
print(f'{len(binaries)} binaries, {len(imports)} unique system imports, {len(unparsed)} ordinal rows')
