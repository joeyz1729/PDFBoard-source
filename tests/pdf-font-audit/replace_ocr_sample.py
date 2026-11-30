import json,random,hashlib
from pathlib import Path
import pypdfium2 as pdfium
base=Path('D:/PDFBoard/tmp/usb-font-audit');m=json.loads((base/'selection.json').read_text(encoding='utf-8'));items=json.loads((base.parent/'usb-pdf-inventory.json').read_text(encoding='utf-8-sig'));random.Random(20261013).shuffle(items);seen={x['sha256'] for x in m['samples']}
for item in items:
 data=Path(item['FullName']).read_bytes();digest=hashlib.sha256(data).hexdigest()
 if digest in seen:continue
 doc=pdfium.PdfDocument(data);n=len(doc);pages=[]
 for no in sorted(set([min(2,n),max(1,(n+1)//2),n])):
  p=doc[no-1];tp=p.get_textpage();modes=[pdfium.raw.FPDFTextObj_GetTextRenderMode(ob.raw) for ob in p.get_objects() if ob.type==pdfium.raw.FPDF_PAGEOBJ_TEXT]
  if tp.count_chars()>=200 and len(modes)>=8 and 3 not in modes:pages.append(no)
  tp.close();p.close()
 doc.close()
 if not pages:continue
 old=m['samples'][13];m['skipped'].append({'file':old['source'],'reason':'replaced after discovering hidden OCR text on selected pages'})
 dest=base/'14.pdf';dest.write_bytes(data);new={'id':'14','source':item['FullName'],'copy':str(dest),'page_count':n,'pages':pages,'sha256':digest};m['samples'][13]=new;m['replacement_seed']=20261013
 (base/'selection.json').write_text(json.dumps(m,ensure_ascii=False,indent=2),encoding='utf-8');(base/'replacement.json').write_text(json.dumps({'output':str(base),'samples':[new]},ensure_ascii=False),encoding='utf-8');print('replacement',ascii(item['FullName']),pages);break
