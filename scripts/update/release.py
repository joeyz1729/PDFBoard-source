# SPDX-License-Identifier: GPL-3.0-only
"""Standard-library-only release preparation and COS publishing. Run Python -I -S.
Credentials/private keys remain DPAPI encrypted locally; never bundled or logged.
COS signing: https://cloud.tencent.com/document/product/436/7778
"""
import argparse,base64,concurrent.futures,hashlib,hmac,json,pathlib,re,subprocess,time,urllib.request,urllib.error,urllib.parse,zlib
import importlib.util
_spec=importlib.util.spec_from_file_location('release_policy',pathlib.Path(__file__).with_name('release_policy.py'))
policy=importlib.util.module_from_spec(_spec);_spec.loader.exec_module(policy)
HOST='pdfboard-updates-1342954620.cos.ap-chongqing.myqcloud.com'
PS=r'C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe'
def digest(b):return hashlib.sha256(b).hexdigest()
def sign(payload,out,key):
    p=out/'payload.json';p.write_bytes(payload)
    result=subprocess.run([PS,'-NoProfile','-NonInteractive','-ExecutionPolicy','Bypass','-File',str(pathlib.Path(__file__).with_name('sign.ps1')),'-Payload',str(p),'-Output',str(out/'signature.txt'),'-Key',str(key)],capture_output=True)
    if result.returncode:raise RuntimeError('Windows native signing failed; no secret output printed')
    return json.dumps({'payload':base64.b64encode(payload).decode(),'signature':(out/'signature.txt').read_text().strip()},separators=(',',':')).encode()
def prepare(args):
    version,sequence=policy.identity();notes=policy.notes(version);commit=policy.source_commit()
    if args.version not in (None,version) or args.sequence not in (None,sequence) or args.notes not in (None,notes):
        raise ValueError('Release arguments differ from version header or CHANGELOG')
    args.version,args.sequence,args.notes=version,sequence,notes
    build=json.loads((args.source/'build-manifest.json').read_text(encoding='utf-8-sig'))
    if build.get('Version')!=version or build.get('SourceCommit')!=commit or build.get('SourceDirty',True):
        raise ValueError('Stage a clean build from the current committed release source')
    if build.get('DataDirectory')!='Qt AppLocalDataLocation/PDFBoard':
        raise ValueError('Release packages must use the default user data directory')
    if build.get('BinarySHA256','').lower()!=digest((args.source/'PDFBoard.exe').read_bytes()):
        raise ValueError('Staged executable differs from build manifest')
    source=args.source.resolve();out=args.output.resolve();out.mkdir(parents=True,exist_ok=True);(out/'blobs').mkdir(exist_ok=True)
    if (out/'manifest.json').exists():raise ValueError('Use a fresh output directory; prepared releases are not overwritten')
    files=[]
    for p in sorted(source.rglob('*')):
        if not p.is_file():continue
        relative=p.relative_to(source).as_posix()
        if any(x.startswith('.') for x in p.relative_to(source).parts) or p.suffix.lower() in ('.pdf','.ubz','.ini','.config','.dpapi','.pdb','.log') or relative=='build-manifest.json':continue
        data=p.read_bytes();packed=len(data).to_bytes(4,'big')+zlib.compress(data,9);sha=digest(packed)
        (out/'blobs'/f'{sha}.qz').write_bytes(packed)
        files.append({'path':relative,'size':len(data),'sha256':digest(data),'packedSize':len(packed),'packedSha256':sha})
    assert any(x['path']=='PDFBoard.exe' for x in files) and any(x['path']=='PDFBoardUpdater.exe' for x in files)
    payload=json.dumps({'schema':1,'platform':'windows-x64','sequence':args.sequence,'version':args.version,'notes':args.notes,'files':files},ensure_ascii=False,separators=(',',':')).encode()
    envelope=sign(payload,out,args.key);(out/'manifest.json').write_bytes(envelope)
    (out/'release-record.json').write_text(json.dumps(policy.record(json.loads(payload),envelope,commit),indent=2),encoding='utf-8')
    print(json.dumps({'files':len(files),'rawBytes':sum(x['size'] for x in files),'packedBytes':sum(x['packedSize'] for x in files)}),flush=True)
def credentials(path):
    # Caller supplies a local DPAPI file, never a plaintext secret argument.
    quoted=str(path.resolve()).replace("'","''")
    code="Add-Type -AssemblyName System.Security;$b=[Convert]::FromBase64String([IO.File]::ReadAllText('"+quoted+"'));$d=[Security.Cryptography.ProtectedData]::Unprotect($b,$null,[Security.Cryptography.DataProtectionScope]::CurrentUser);try{[Console]::Out.Write([Text.Encoding]::UTF8.GetString($d))}finally{[Array]::Clear($d,0,$d.Length)}"
    proc=subprocess.run([PS,'-NoProfile','-NonInteractive','-Command',code],capture_output=True)
    if proc.returncode:raise RuntimeError('Cannot decrypt local COS authorization')
    return json.loads(proc.stdout.decode('utf-8-sig'))
def put(key,data,creds,mutable=False):
    path='/updates/v1/'+key;now=int(time.time());period=f'{now-60};{now+1800}'
    sign_key=hmac.new(creds['SecretKey'].encode(),period.encode(),'sha1').hexdigest()
    http=f'put\n{path}\n\nhost={HOST}\n'
    to_sign=f'sha1\n{period}\n{hashlib.sha1(http.encode()).hexdigest()}\n'
    signature=hmac.new(sign_key.encode(),to_sign.encode(),'sha1').hexdigest()
    auth=f"q-sign-algorithm=sha1&q-ak={creds['SecretId']}&q-sign-time={period}&q-key-time={period}&q-header-list=host&q-url-param-list=&q-signature={signature}"
    headers={'Authorization':auth,'Host':HOST,'Content-Type':'application/json' if key.endswith('.json') else 'application/octet-stream','Cache-Control':'no-cache, max-age=0' if mutable else 'public, max-age=31536000, immutable'}
    for attempt in range(4):
        try:
            req=urllib.request.Request('https://'+HOST+path,data=data,method='PUT',headers=headers)
            with urllib.request.urlopen(req,timeout=120) as response:
                if response.status!=200:raise RuntimeError('COS PUT failed')
            return
        except urllib.error.HTTPError as e:
            if e.code<500:raise RuntimeError(f'COS PUT HTTP {e.code}') from None
        except (TimeoutError,urllib.error.URLError):pass
        if attempt==3:raise RuntimeError('COS upload failed after retries')
        time.sleep(attempt+1)
def publish(args):
    out=args.output.resolve();envelope=(out/'manifest.json').read_bytes();payload=json.loads(base64.b64decode(json.loads(envelope)['payload']))
    record=json.loads((out/'release-record.json').read_text(encoding='utf-8'))
    if record['manifestSHA256']!=digest(envelope) or record['version']!=payload['version'] or record['sequence']!=payload['sequence']:
        raise ValueError('Release record does not match manifest')
    def remote(key):
        try:
            with urllib.request.urlopen(f'https://{HOST}/updates/v1/{key}',timeout=30) as response:return response.read()
        except urllib.error.HTTPError as e:
            if e.code==404:return None
            raise
    version_key='versions/'+payload['version']+'.json'
    policy.check_remote(payload,envelope,remote(version_key),remote('channels/stable.json'))
    creds=credentials(args.credentials)
    blobs={x['packedSha256'] for x in payload['files']}
    def one(sha):
        data=(out/'blobs'/f'{sha}.qz').read_bytes()
        if digest(data)!=sha:raise RuntimeError('Local blob corrupted')
        # Hash-addressed blobs are immutable and safe to resume publishing.
        try:
            with urllib.request.urlopen(urllib.request.Request(f'https://{HOST}/updates/v1/blobs/{sha}.qz',method='HEAD'),timeout=30) as res:
                if int(res.headers.get('Content-Length','-1'))==len(data):return
        except (urllib.error.URLError,TimeoutError):pass
        put(f'blobs/{sha}.qz',data,creds)
    with concurrent.futures.ThreadPoolExecutor(max_workers=6) as pool:
        for i,_ in enumerate(pool.map(one,sorted(blobs)),1):
            if i%100==0:print(f'Uploaded/verified {i}/{len(blobs)} blobs',flush=True)
    # Recheck after upload too. Publishing is a serialized maintainer operation.
    policy.check_remote(payload,envelope,remote(version_key),remote('channels/stable.json'))
    put(version_key,envelope,creds)
    # Only publish the channel pointer after every referenced blob succeeds.
    put('channels/stable.json',envelope,creds,True)
    with urllib.request.urlopen(f'https://{HOST}/updates/v1/channels/stable.json',timeout=30) as response:
        if response.read()!=envelope:raise RuntimeError('Published channel verification failed')
    record.update(status='published',publishedAt=time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime()))
    (out/'release-record.json').write_text(json.dumps(record,indent=2),encoding='utf-8')
    print('Published and verified '+payload['version'],flush=True)
if __name__=='__main__':
    parser=argparse.ArgumentParser();sub=parser.add_subparsers(dest='command',required=True)
    p=sub.add_parser('prepare');p.add_argument('--source',type=pathlib.Path,required=True);p.add_argument('--output',type=pathlib.Path,required=True);p.add_argument('--key',type=pathlib.Path,required=True);p.add_argument('--version');p.add_argument('--sequence',type=int);p.add_argument('--notes')
    p=sub.add_parser('publish');p.add_argument('--output',type=pathlib.Path,required=True);p.add_argument('--credentials',type=pathlib.Path,required=True)
    args=parser.parse_args()
    try:(prepare if args.command=='prepare' else publish)(args)
    except Exception as e:raise SystemExit(type(e).__name__+': '+str(e)) from None
