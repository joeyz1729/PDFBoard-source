"""Real application close-hook regression with the previously shipped updater.

Copies a portable runtime into a NEW directory; never runs the source runtime.
The test executable must be built from PDFBoardTests.pro, not the product EXE.
"""
import argparse, hashlib, importlib.util, json, os, pathlib, re, shutil, subprocess, zlib

p = argparse.ArgumentParser()
p.add_argument('--runtime', type=pathlib.Path, required=True)
p.add_argument('--key', type=pathlib.Path, required=True)
p.add_argument('--output', type=pathlib.Path, required=True)
p.add_argument('--test-binary', type=pathlib.Path,
               help='Explicit PDFBoardTests.exe from the selected isolated build profile')
a = p.parse_args()
repo = pathlib.Path(__file__).resolve().parents[2]
test_binary = (a.test_binary or repo/'build/win32/release/product/PDFBoardTests.exe').resolve(strict=True)
spec = importlib.util.spec_from_file_location('release', repo/'scripts/update/release.py')
release = importlib.util.module_from_spec(spec)
spec.loader.exec_module(release)
version, sequence = release.policy.identity()
a.output.mkdir(parents=True, exist_ok=False)
root = a.output/'PDFBoard'
shutil.copytree(a.runtime, root, ignore=shutil.ignore_patterns('.pdfboard-update'))
(root/'.pdfboard-update').mkdir()
# Consecutive updates have a health file from the previous successful release.
# The old updater keeps this file open while waiting; a fresh install misses it.
(root/'.pdfboard-update/health.json').write_text(json.dumps(dict(token='previous-release', version='test.old')))
data = a.output/'lasso-test-data'
data.mkdir()
config = root/'etc/PDFBoard.config'
text = re.sub(r'^DataDirectory=.*\n?', '', config.read_text(encoding='utf-8-sig'), flags=re.M)
config.write_text(text.replace('[App]', '[App]\nDataDirectory='+data.as_posix()), encoding='utf-8')
stage = a.output/'stage'
(stage/'files').mkdir(parents=True)
files = []
for name, source in [('PDFBoard.exe', test_binary),
                     ('PDFBoardUpdater.exe', root/'PDFBoardUpdater.exe')]:
    b = source.read_bytes()
    (stage/'files'/name).write_bytes(b)
    packed = len(b).to_bytes(4, 'big')+zlib.compress(b)
    files.append(dict(path=name, size=len(b), sha256=hashlib.sha256(b).hexdigest(),
                      packedSize=len(packed), packedSha256=hashlib.sha256(packed).hexdigest()))
payload = json.dumps(dict(schema=1, platform='windows-x64', version=version,
                          sequence=sequence, files=files)).encode()
(stage/'manifest.json').write_bytes(release.sign(payload, stage, a.key))
env = os.environ.copy()
env['PATH'] = str(pathlib.Path(os.environ['SystemRoot'])/'System32')
env['PDFBOARD_TEST_UPDATE_CLOSE'] = '1'
# Run a copy outside the installation, just like the production runner.
runner = a.output/'runner'
runner.mkdir()
for source in root.iterdir():
    if source.is_file() and (source.suffix.lower()=='.dll' or source.name=='PDFBoardUpdater.exe'):
        shutil.copy2(source, runner/source.name)
result = subprocess.run([str(runner/'PDFBoardUpdater.exe'), '--root', str(root),
                         '--stage', str(stage), '--quiet'], env=env,
                        capture_output=True, timeout=120, creationflags=0x08000000)
journal = json.loads((root/'.pdfboard-update/transaction.json').read_text())
app = json.loads((data/'update-close-results.json').read_text())
new_retained = hashlib.sha256((root/'PDFBoard.exe').read_bytes()).hexdigest()==files[0]['sha256']
report = dict(passed=result.returncode==0 and journal['state']=='healthy' and app['passed'] and new_retained,
              updaterExit=result.returncode, state=journal['state'], application=app,
              newBinaryRetained=new_retained, version=version, previousRuntime=str(a.runtime),
              testBinary=str(test_binary), testBinarySHA256=files[0]['sha256'])
(a.output/'results.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
print(json.dumps(report))
raise SystemExit(0 if report['passed'] else 1)
