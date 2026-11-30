import json,random,hashlib,logging
from pathlib import Path
import pypdfium2 as pdfium
from pypdf import PdfReader
logging.getLogger('pypdf').setLevel(logging.ERROR)
base=Path('D:/PDFBoard/tmp/usb-font-audit');base.mkdir(exist_ok=True)
items=json.loads(Path('D:/PDFBoard/tmp/usb-pdf-inventory.json').read_text(encoding='utf-8-sig'));rng=random.Random(20261012);rng.shuffle(items)
samples=[];skipped=[];seen=set()
for item in items:
 if len(samples)>=30:break
 path=Path(item['FullName'])
 try:
  data=path.read_bytes();doc=pdfium.PdfDocument(data);n=len(doc);candidates=sorted(set([min(2,n),max(1,(n+1)//2),n,rng.randint(1,n)]));pages=[]
  for number in candidates:
   page=doc[number-1];tp=page.get_textpage();count=tp.count_chars();tp.close()
   texts=sum(1 for ob in page.get_objects() if ob.type==pdfium.raw.FPDF_PAGEOBJ_TEXT);page.close()
   if count>=200 and texts>=8:pages.append(number)
  doc.close()
  if not pages:skipped.append({'file':str(path),'reason':'no substantial native text on sampled pages'});continue
  digest=hashlib.sha256(data).hexdigest()
  if digest in seen:continue
  seen.add(digest);id=f'{len(samples)+1:02}';dest=base/(id+'.pdf');dest.write_bytes(data)
  samples.append({'id':id,'source':str(path),'copy':str(dest),'page_count':n,'pages':pages[:3],'sha256':digest})
 except Exception as e:skipped.append({'file':str(path),'reason':str(e)})
 (base/'selection.json').write_text(json.dumps({'seed':20261012,'inventory_count':len(items),'output':str(base),'samples':samples,'skipped':skipped},ensure_ascii=False,indent=2),encoding='utf-8')
 print(len(samples),len(skipped),flush=True)
print('done')
