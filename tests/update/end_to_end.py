"""Runs real updater processes against isolated fake applications; never touches the working app."""
import argparse,base64,hashlib,json,pathlib,shutil,subprocess,time,zlib,importlib.util,os
p=argparse.ArgumentParser();p.add_argument('--runtime',type=pathlib.Path,required=True);p.add_argument('--key',type=pathlib.Path,required=True);p.add_argument('--output',type=pathlib.Path,required=True);p.add_argument('--fake-app',type=pathlib.Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False)
repo=pathlib.Path(__file__).resolve().parents[2];spec=importlib.util.spec_from_file_location('release',repo/'scripts/update/release.py');release=importlib.util.module_from_spec(spec);spec.loader.exec_module(release)
runner=a.output/'runner';runner.mkdir(exist_ok=True);shutil.copy2(a.runtime/'PDFBoardUpdater.exe',runner/'PDFBoardUpdater.exe');runtime=a.runtime.resolve(); core_names=['Qt6Core.dll','icuin74.dll','icuuc74.dll','icudt74.dll','zlib1.dll','double-conversion.dll','pcre2-16.dll','zstd.dll','concrt140.dll','msvcp140.dll','msvcp140_1.dll','msvcp140_2.dll','vcruntime140.dll','vcruntime140_1.dll']; qt=runtime/'Qt6Core.dll'
for name in core_names:
 source=runtime/name
 if source.exists():shutil.copy2(source,runner/name)
isolated_env=os.environ.copy();isolated_env['PATH']=str(pathlib.Path(os.environ['SystemRoot'])/'System32')
fake_app=(a.fake_app or repo/'build/update-tests/FakeApp.exe').resolve(strict=True)
new=fake_app.read_bytes();old=new+b'old-version-marker';checks=[]
def check(name,ok):checks.append(dict(name=name,passed=bool(ok)))
for mode in ('healthy','startup-failure','parent-wait','recovery'):
 root=a.output/mode;root.mkdir(exist_ok=True);stage=root/'stage';(stage/'files').mkdir(parents=True,exist_ok=True);(root/'.pdfboard-update').mkdir(exist_ok=True)

 for name in core_names:
  if (runner/name).exists():shutil.copy2(runner/name,root/name)
 (root/'PDFBoard.exe').write_bytes(old);(root/'lesson.pdf').write_bytes(b'user lesson');(root/'settings.ini').write_bytes(b'user settings')
 data={'PDFBoard.exe':new,'PDFBoardUpdater.exe':(runner/'PDFBoardUpdater.exe').read_bytes()};files=[]
 for name,b in data.items():
  (stage/'files'/name).write_bytes(b);packed=len(b).to_bytes(4,'big')+zlib.compress(b);files.append(dict(path=name,size=len(b),sha256=hashlib.sha256(b).hexdigest(),packedSize=len(packed),packedSha256=hashlib.sha256(packed).hexdigest()))
 payload=json.dumps(dict(schema=1,platform='windows-x64',sequence=9,version='test.9',files=files)).encode();(stage/'manifest.json').write_bytes(release.sign(payload,stage,a.key))
 args=[str(runner/'PDFBoardUpdater.exe'),'--root',str(root),'--stage',str(stage),'--quiet']
 if mode=='startup-failure':(root/'fail-startup').touch()
 if mode=='parent-wait':
  import sys
  parent=subprocess.Popen([sys.executable,'-I','-S','-c','import time;time.sleep(2)']);args+=['--parent',str(parent.pid)]
 if mode=='recovery':
  backup=root/'.pdfboard-update/backup';backup.mkdir(exist_ok=True);(backup/'PDFBoard.exe').write_bytes(old);(root/'PDFBoard.exe').write_bytes(b'incomplete install');(root/'.pdfboard-update/transaction.json').write_text(json.dumps(dict(state='installing',entries=[dict(path='PDFBoard.exe',hadOld=True)])))
  args+=['--recover']
 proc=subprocess.Popen(args,stdout=subprocess.PIPE,stderr=subprocess.PIPE,env=isolated_env,creationflags=0x08000000)
 if mode=='parent-wait':time.sleep(.5);check('never replaces files while parent is alive',(root/'PDFBoard.exe').read_bytes()==old)
 stdout,stderr=proc.communicate(timeout=20);time.sleep(.5)
 j=json.loads((root/'.pdfboard-update/transaction.json').read_text())
 if mode in ('healthy','parent-wait'):check(mode+' confirms healthy startup',proc.returncode==0 and j['state']=='healthy' and (root/'PDFBoard.exe').read_bytes()==new)
 else:check(mode+' restores and relaunches old application',j['state']=='rolledback' and (root/'PDFBoard.exe').read_bytes()==old and (root/'old-restarted').exists())
 check(mode+' preserves user files',(root/'lesson.pdf').read_bytes()==b'user lesson' and (root/'settings.ini').read_bytes()==b'user settings')
report=dict(failures=sum(not x['passed'] for x in checks),checks=checks,fakeApp=str(fake_app),fakeAppSHA256=hashlib.sha256(new).hexdigest());(a.output/'results.json').write_text(json.dumps(report,indent=2));print(json.dumps(report));raise SystemExit(bool(report['failures']))
