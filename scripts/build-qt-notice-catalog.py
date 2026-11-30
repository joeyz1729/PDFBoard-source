"""Extract Qt 6.9.1 SDK license texts as a source-reference catalog, NOT a binary SBOM.

The distributed OpenBoard Qt build differs from this SDK. The output explicitly
keeps that limitation; collecting texts does not establish build provenance.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import urllib.request


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--sdk', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    args = p.parse_args()
    args.output.mkdir(parents=True, exist_ok=False)
    packages, extracted, source_files, ids = [], {}, [], set()
    for f in sorted((args.sdk / 'sbom').glob('*.spdx.json')):
        if any(x in f.name for x in ('qtserialport', 'qtshadertools', 'qttools')):
            continue
        b = f.read_bytes()
        r = json.loads(b)
        source_files.append({'file': f.name, 'sha256': hashlib.sha256(b).hexdigest()})
        for item in r.get('packages', []):
            packages.append({'module': f.name, **{k: item.get(k) for k in
                ('name', 'versionInfo', 'copyrightText', 'licenseConcluded', 'licenseDeclared')}})
            for key in ('licenseConcluded', 'licenseDeclared'):
                ids.update(re.findall(r'[A-Za-z0-9][A-Za-z0-9.+-]*', item.get(key, '')))
        for item in r.get('hasExtractedLicensingInfos', []):
            key, text = item['licenseId'], item['extractedText']
            if key in extracted and extracted[key] != text:
                raise ValueError('Conflicting license ID: ' + key)
            extracted[key] = text
    ids -= set(extracted)
    ids -= {'AND', 'OR', 'WITH', 'NONE', 'NOASSERTION'}
    texts = args.output / 'texts'
    texts.mkdir()
    manifest = []
    for key, text in sorted(extracted.items()):
        data = text.encode('utf-8')
        (texts / (key + '.txt')).write_bytes(data)
        manifest.append({'file': 'texts/' + key + '.txt', 'sha256': hashlib.sha256(data).hexdigest(),
                         'source': 'Verbatim extractedText in listed Qt 6.9.1 SDK SBOM'})
    for key in sorted(ids):
        url = 'https://raw.githubusercontent.com/spdx/license-list-data/v3.27.0/text/' + key + '.txt'
        with urllib.request.urlopen(url, timeout=30) as response:
            data = response.read()
        if len(data) < 80 or b'<html' in data.lower():
            raise ValueError('Unexpected license response: ' + key)
        (texts / (key + '.txt')).write_bytes(data)
        manifest.append({'file': 'texts/' + key + '.txt', 'sha256': hashlib.sha256(data).hexdigest(), 'source': url})
        print(key, flush=True)
    record = {'scope': 'Qt 6.9.1 SDK source-reference notices; not the shipped binary SBOM',
              'binaryProvenanceVerified': False, 'sourceFiles': source_files,
              'packages': packages, 'texts': manifest}
    (args.output / 'catalog.json').write_text(json.dumps(record, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(f'{len(packages)} package records; {len(manifest)} license texts')


if __name__ == '__main__':
    main()
