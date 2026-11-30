"""Read PE import tables with MSVC dumpbin; never execute the inspected binaries."""
import argparse,json,os,pathlib,re,subprocess
p=argparse.ArgumentParser();p.add_argument('directory',type=pathlib.Path);p.add_argument('--dumpbin',required=True);p.add_argument('--output',type=pathlib.Path,required=True);a=p.parse_args();root=a.directory.resolve();system=pathlib.Path(os.environ['SystemRoot'])/'System32';missing=[];count=0
for binary in root.rglob('*'):
 if binary.suffix.lower() not in ('.exe','.dll') or binary.parent.name=='Support':continue
 result=subprocess.run([a.dumpbin,'/DEPENDENTS',str(binary)],capture_output=True)
 if result.returncode:raise SystemExit('Cannot read PE imports: '+str(binary))
 count+=1
 for line in result.stdout.decode('utf-8',errors='replace').splitlines():
  name=line.strip()
  if not re.fullmatch(r'[A-Za-z0-9_.-]+\.dll',name,re.I):continue
  if name.lower().startswith(('api-ms-','ext-ms-')):continue
  if not any((folder/name).is_file() for folder in (root,binary.parent,system)):
   missing.append({'file':binary.relative_to(root).as_posix(),'dependency':name})
report={'binaries':count,'unresolved':missing,'systemScope':'Current Windows host; not proof of support on earlier Windows builds'};a.output.write_text(json.dumps(report,indent=2),encoding='utf-8');print(json.dumps(report));raise SystemExit(bool(missing))
