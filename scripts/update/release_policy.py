"""Release identity and changelog checks; standard library only."""
import hashlib
import json
import pathlib
import re
import subprocess

ROOT = pathlib.Path(__file__).resolve().parents[2]

def identity(root=ROOT):
    header = (root / 'src/core/UBPDFBoardVersion.h').read_text(encoding='utf-8')
    version = re.search(r'#define PDFBOARD_VERSION "([^"]+)"', header)[1]
    sequence = int(re.search(r'#define PDFBOARD_UPDATE_SEQUENCE (\d+)', header)[1])
    match = re.fullmatch(r'(\d+)\.(\d+)\.(\d+)(?:-preview\.(\d+))?', version)
    if not match or sequence < 1:
        raise ValueError('Invalid release version or update sequence')
    rc = tuple(map(int, re.search(r'#define PDFBOARD_VERSION_RC ([\d,]+)', header)[1].split(',')))
    if rc != tuple(int(x or 0) for x in match.groups()):
        raise ValueError('Windows resource version differs from application version')
    return version, sequence

def notes(version, root=ROOT):
    text = (root / 'CHANGELOG.md').read_text(encoding='utf-8')
    pattern = r'^## ' + re.escape(version) + r' — \d{4}-\d{2}-\d{2}\s*\n(.*?)(?=^## |\Z)'
    matches = re.findall(pattern, text, re.M | re.S)
    if len(matches) != 1 or not matches[0].strip():
        raise ValueError('Release needs exactly one dated CHANGELOG entry')
    return matches[0].strip()

def source_commit(root=ROOT):
    def git(*args):
        return subprocess.check_output(['git', '-C', str(root), *args], text=True).strip()
    if git('status', '--porcelain', '--untracked-files=normal'):
        raise ValueError('Commit reviewed source and release notes before preparing a release')
    return git('rev-parse', 'HEAD')

def check_remote(payload, envelope, existing_version, stable):
    if existing_version is not None and existing_version != envelope:
        raise ValueError('Published version is immutable; increment version and sequence')
    if stable is not None:
        import base64
        current = json.loads(base64.b64decode(json.loads(stable)['payload']))
        if payload['sequence'] < current['sequence']:
            raise ValueError('Refusing to move stable backwards')
        if payload['sequence'] == current['sequence'] and envelope != stable:
            raise ValueError('Update sequence already belongs to another release')

def record(payload, envelope, commit):
    return {'version': payload['version'], 'sequence': payload['sequence'],
            'sourceCommit': commit, 'manifestSHA256': hashlib.sha256(envelope).hexdigest(),
            'notesSHA256': hashlib.sha256(payload['notes'].encode()).hexdigest(),
            'fileCount': len(payload['files']), 'status': 'prepared'}

if __name__ == '__main__':
    version, sequence = identity()
    notes(version)
    print(json.dumps({'version': version, 'sequence': sequence, 'changelog': 'OK'}))
