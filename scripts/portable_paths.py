"""Short notice paths and an extraction-path budget for teacher ZIPs (build-time only)."""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[1]
TOP = 'PDFBoard'
MAX_ENTRY = 120  # leaves 139 UTF-16 units for the destination under classic MAX_PATH
MAX_ZIP_STEM = 32
ALIASES = {'licenses/runtime/qt-source-reference/': 'licenses/runtime/qt-ref/',
           'licenses/runtime/qtbase-compat-6.9.1/': 'licenses/runtime/qt-base/'}
REFERENCE_DOCS = {'THIRD-PARTY-NOTICES.txt', 'SOURCE-REFERENCES.md',
                  'licenses/runtime/THIRD-PARTY-NOTICES.txt', 'licenses/runtime/SOURCE-REFERENCES.md'}

def sha(data):
    return hashlib.sha256(data).hexdigest().upper()

def units(value):
    return len(value.encode('utf-16-le')) // 2

def validate_names(names, zip_stem):
    if units(zip_stem) > MAX_ZIP_STEM:
        raise ValueError('ZIP basename exceeds extraction budget')
    seen = set()
    for name in names:
        path = PurePosixPath(name)
        if path.is_absolute() or any(p in ('..', '.') for p in name.split('/')) or '\\' in name or ':' in name:
            raise ValueError('Unsafe archive path: '+name)
        if name.casefold() in seen:
            raise ValueError('Case-insensitive path collision: '+name)
        seen.add(name.casefold())
        if units(name) > MAX_ENTRY:
            raise ValueError('Archive path too long: '+name)

def target_name(name):
    for old, new in ALIASES.items():
        if name.startswith(old):
            target = PurePosixPath(new + name[len(old):])
            if units(target.name) > 48:
                target = target.with_name('L-' + hashlib.sha256(name.encode()).hexdigest()[:16] + target.suffix)
            return str(target)
    return name

def compact(root):
    """Only run on a newly staged package. Leave source notices unmodified."""
    root = root.resolve(strict=True)
    marker = root/'licenses/PATHS.json'
    if marker.exists():
        if any((root/prefix.rstrip('/')).exists() for prefix in ALIASES):
            raise ValueError('Mixed old/short license trees; use the original runtime source')
        # Idempotent for stage callers; the index is the authoritative old-to-new map.
        validate_names([TOP+'/'+p.relative_to(root).as_posix() for p in root.rglob('*') if p.is_file()], 'PDFBoard')
        return json.loads(marker.read_text('utf-8'))
    paths = sorted(p for p in root.rglob('*') if p.is_file())
    mapping = {p.relative_to(root).as_posix(): target_name(p.relative_to(root).as_posix()) for p in paths}
    case_names = {name.casefold(): name for name in mapping}
    validate_names([TOP+'/'+n for n in mapping.values()], 'PDFBoard')
    entries = []
    for p in paths:
        old = p.relative_to(root).as_posix()
        new = mapping[old]
        data = p.read_bytes()
        if old == 'licenses/runtime/qt-source-reference/catalog.json':
            catalog = json.loads(data.decode('utf-8-sig'))
            # Preserve SPDX license identities. Only the on-disk text paths change.
            for item in catalog['texts']:
                source = str(PurePosixPath(old).parent / item['file'])
                stored = case_names[source.casefold()]
                actual = mapping[stored]
                expected = item['sha256'].upper()
                if sha((root/stored).read_bytes()) != expected:
                    # An old SDK export collapsed ICU/icu on Windows. Recover only
                    # exact bytes from the catalogued, hash-verified SDK evidence.
                    recovery = ROOT/'resources/runtime-licenses/path-recovery'/(expected.lower()+'.txt')
                    recovered = recovery.read_bytes()
                    if sha(recovered) != expected:
                        raise ValueError('Recovery text differs from catalog hash')
                    actual = 'licenses/runtime/qt-ref/texts/R-'+expected[:16].lower()+'.txt'
                    target = root/actual
                    target.parent.mkdir(parents=True, exist_ok=True)
                    if target.exists() and target.read_bytes()!=recovered:
                        raise ValueError('Recovery path collision')
                    target.write_bytes(recovered)
                    entries.append({'original':source,'path':actual,'originalSHA256':expected,
                                    'sha256':expected,'referenceIndexUpdated':False,'recoveredFromVerifiedSDK':True})
                item['file'] = str(PurePosixPath(actual).relative_to(PurePosixPath(new).parent))
            data = (json.dumps(catalog, ensure_ascii=False, indent=2)+'\n').encode('utf-8')
        elif old in REFERENCE_DOCS:
            text = data.decode('utf-8-sig')
            for before, after in ALIASES.items():
                text = text.replace(before, after).replace(before.removeprefix('licenses/runtime/'), after.removeprefix('licenses/runtime/'))
            data = text.encode('utf-8')
        original_hash = sha(p.read_bytes())
        if new != old:
            target = root/new
            target.parent.mkdir(parents=True, exist_ok=True)
            if target.exists():
                raise ValueError('Refusing to overwrite '+new)
            target.write_bytes(data)
            p.unlink()
        elif sha(data) != original_hash:
            p.write_bytes(data)
        if old.startswith('licenses/'):
            entries.append({'original': old, 'path': new, 'originalSHA256': original_hash,
                            'sha256': sha(data), 'referenceIndexUpdated': sha(data) != original_hash})
    for p in sorted((p for p in root.rglob('*') if p.is_dir()), key=lambda p:len(p.parts), reverse=True):
        if not any(p.iterdir()): p.rmdir()
    marker.parent.mkdir(exist_ok=True)
    marker.write_text(json.dumps(entries, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')
    (root/'licenses/README.txt').write_text(
        'License texts retain their full original contents. Short paths allow Windows Explorer extraction.\n'
        'PATHS.json maps original names to packaged paths and hashes. License identifiers are unchanged.\n'
        'runtime/qt-ref/catalog.json points to the shortened text filenames.\n', encoding='utf-8')
    catalog = json.loads((root/'licenses/runtime/qt-ref/catalog.json').read_text('utf-8'))
    for item in catalog['texts']:
        file = root/'licenses/runtime/qt-ref'/item['file']
        if sha(file.read_bytes()).lower() != item['sha256'].lower():
            raise ValueError('Broken license text reference: '+item['file'])
    validate_names([TOP+'/'+p.relative_to(root).as_posix() for p in root.rglob('*') if p.is_file()], 'PDFBoard')
    return entries

def repackage(source, expected, output, revision):
    """Repackage a verified immutable ZIP; preserve original binary/source identity."""
    source, output = source.resolve(strict=True), output.resolve()
    if output.exists() or output.with_suffix('').exists():
        raise ValueError('New ZIP and staging directory required')
    if sha(source.read_bytes()) != expected.upper():
        raise ValueError('Source ZIP hash mismatch')
    commit = subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip()
    if subprocess.check_output(['git','status','--porcelain'],cwd=ROOT,text=True).strip():
        raise ValueError('Commit packaging changes first')
    stage = output.with_suffix('')
    with zipfile.ZipFile(source) as z:
        files = [n for n in z.namelist() if not n.endswith('/')]
        tops = {n.split('/')[0] for n in files}
        if len(tops)!=1: raise ValueError('Expected one package root')
        relative = [n.split('/',1)[1] for n in files]
        # Validate traversal/collisions before writing. Old names may exceed the new budget.
        for name in relative:
            if name.startswith('/') or '\\' in name or ':' in name or '..' in name.split('/'):
                raise ValueError('Unsafe input path')
        if len(set(n.casefold() for n in relative)) != len(relative): raise ValueError('Input path collision')
        validate_names([TOP+'/'+target_name(n) for n in relative], output.stem)
        stage.mkdir(parents=True)
        for name, rel in zip(files, relative):
            p=stage/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(z.read(name))
    compact(stage)
    mpath=stage/'build-manifest.json'
    manifest=json.loads(mpath.read_text('utf-8-sig'))
    if sha((stage/'PDFBoard.exe').read_bytes())!=manifest['BinarySHA256']: raise ValueError('Wrong binary identity')
    manifest.update(PackageRevision=revision, PackagingSourceCommit=commit, PackagingSourceDirty=False,
                    RepackagedFromZIP_SHA256=expected.upper(), ArchiveRoot=TOP, MaximumArchivePath=MAX_ENTRY)
    mpath.write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    paths=sorted(p for p in stage.rglob('*') if p.is_file())
    validate_names([TOP+'/'+p.relative_to(stage).as_posix() for p in paths],output.stem)
    with zipfile.ZipFile(output,'x',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
        for p in paths:z.write(p,TOP+'/'+p.relative_to(stage).as_posix())
    record={'PackagingSourceCommit':commit,'ProductSourceCommit':manifest['SourceCommit'],
            'PackageRevision':revision,'SourceZIP_SHA256':expected.upper(),'ZIP':str(output),
            'SHA256':sha(output.read_bytes()),'Bytes':output.stat().st_size,'Files':len(paths),
            'MaxArchivePath':max(units(TOP+'/'+p.relative_to(stage).as_posix()) for p in paths),
            'EXE_SHA256':manifest['BinarySHA256']}
    output.with_suffix('.json').write_text(json.dumps(record,ensure_ascii=False,indent=2),encoding='utf-8')
    print(json.dumps(record))

if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    sub=parser.add_subparsers(dest='mode',required=True)
    p=sub.add_parser('compact');p.add_argument('directory',type=Path)
    p=sub.add_parser('check');p.add_argument('zip',type=Path)
    p=sub.add_parser('repackage');p.add_argument('source',type=Path);p.add_argument('--sha256',required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--revision',required=True)
    args=parser.parse_args()
    if args.mode=='compact': compact(args.directory)
    elif args.mode=='check':
        with zipfile.ZipFile(args.zip) as z: validate_names(z.namelist(),args.zip.stem)
        print('Archive path budget passed')
    else: repackage(args.source,args.sha256,args.output,args.revision)
