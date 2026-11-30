"""Exercise shipped updater rejection/recovery with a fake app, without private keys.

This does NOT prove an old product can install a newly signed release. Source
runtimes are read-only; output must be new. Run with Python -I -S on Windows.
"""
import argparse
import base64
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import time


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runtime', type=Path, required=True)
    parser.add_argument('--manifest', type=Path, required=True)
    parser.add_argument('--fake-app', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    source = args.runtime.resolve(strict=True)
    output = args.output.resolve()
    if output == source or source in output.parents:
        parser.error('Output must be outside the source runtime')
    output.mkdir(parents=True, exist_ok=False)
    runner = output / 'runner'
    runner.mkdir()
    binaries = [source / 'PDFBoardUpdater.exe', *source.glob('*.dll')]
    source_hashes = {p.name: sha(p) for p in binaries}
    for path in binaries:
        shutil.copy2(path, runner / path.name)
    env = os.environ.copy()
    env['PATH'] = str(Path(os.environ['SystemRoot']) / 'System32')
    temp = output / 'temp'
    temp.mkdir()
    env['TEMP'] = env['TMP'] = str(temp)
    checks = []
    processes = []

    def check(name, passed):
        checks.append(dict(name=name, passed=bool(passed)))

    try:
        for mode in ('invalid-signature', 'missing-staging', 'recovery'):
            root = output / mode
            root.mkdir()
            for path in runner.glob('*.dll'):
                shutil.copy2(path, root / path.name)
            shutil.copy2(args.fake_app, root / 'PDFBoard.exe')
            old_hash = sha(root / 'PDFBoard.exe')
            (root / 'lesson.pdf').write_bytes(b'isolated teacher file sentinel')
            (root / 'settings.ini').write_bytes(b'isolated settings sentinel')
            work = root / '.pdfboard-update'
            work.mkdir()
            stage = root / 'stage'
            stage.mkdir()
            envelope = json.loads(args.manifest.read_bytes())
            if mode == 'invalid-signature':
                payload = base64.b64decode(envelope['payload']) + b' '
                envelope['payload'] = base64.b64encode(payload).decode()
            (stage / 'manifest.json').write_text(json.dumps(envelope), encoding='utf-8')
            command = [str(runner / 'PDFBoardUpdater.exe'), '--root', str(root),
                       '--stage', str(stage), '--quiet']
            if mode == 'recovery':
                backup = work / 'backup'
                backup.mkdir()
                shutil.copy2(root / 'PDFBoard.exe', backup / 'PDFBoard.exe')
                (root / 'PDFBoard.exe').write_bytes(b'incomplete replacement')
                (work / 'transaction.json').write_text(json.dumps(dict(
                    state='installing', entries=[dict(path='PDFBoard.exe', hadOld=True)])))
                command.append('--recover')
            result = subprocess.run(command, env=env, capture_output=True,
                                    timeout=30, creationflags=0x08000000)
            processes.append(dict(mode=mode, exitCode=result.returncode))
            deadline = time.monotonic() + 5
            while not (root / 'old-restarted').exists() and time.monotonic() < deadline:
                time.sleep(0.05)
            check(mode + ': exit code', result.returncode == (0 if mode == 'recovery' else 1))
            check(mode + ': old app bytes retained/restored', sha(root / 'PDFBoard.exe') == old_hash)
            check(mode + ': old app relaunched', (root / 'old-restarted').exists())
            check(mode + ': teacher file unchanged',
                  (root / 'lesson.pdf').read_bytes() == b'isolated teacher file sentinel')
            check(mode + ': settings unchanged',
                  (root / 'settings.ini').read_bytes() == b'isolated settings sentinel')
            if mode == 'recovery':
                check('recovery: rolledback journal',
                      json.loads((work / 'transaction.json').read_bytes())['state'] == 'rolledback')
            else:
                check(mode + ': no installation transaction', not (work / 'transaction.json').exists())
    except Exception as error:
        checks.append(dict(name='unexpected process/test failure', passed=False,
                           error=type(error).__name__ + ': ' + str(error)))
    check('source runtime binaries unchanged', all(sha(source / name) == digest
                                                  for name, digest in source_hashes.items()))
    report = dict(passed=all(c['passed'] for c in checks), runtime=str(source),
                  updaterSHA256=source_hashes['PDFBoardUpdater.exe'],
                  scope='shipped updater with fake app; not a signed product upgrade',
                  processes=processes, checks=checks)
    (output / 'results.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
    print(json.dumps(report))
    return 0 if report['passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
