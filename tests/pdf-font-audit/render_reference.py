import json,subprocess
from pathlib import Path
import pypdfium2 as pdfium
from pypdf import PdfReader
base=Path('D:/PDFBoard/tmp/usb-font-audit');manifest=json.loads((base/'selection.json').read_text(encoding='utf-8'));report=[]
fonttool='pdffonts'
for s in manifest['samples']:
 fonts={};reader=PdfReader(s['copy'])
 for number in s['pages']:
  resources=reader.pages[number-1].get('/Resources',{}).get_object();fs=resources.get('/Font',{})
  if hasattr(fs,'get_object'):fs=fs.get_object()
  for f in fs.values():
   f=f.get_object();desc=f.get('/FontDescriptor');sub=f.get('/DescendantFonts')
   if sub:desc=sub[0].get_object().get('/FontDescriptor')
   desc=desc.get_object() if desc else {}
   fonts[str(f.get('/BaseFont','?'))]={'type':str(f.get('/Subtype','?')),'embedded':any(k in desc for k in ['/FontFile','/FontFile2','/FontFile3']),'encoding':str(f.get('/Encoding','?'))[:120]}
 (base/(s['id']+'-fonts.json')).write_text(json.dumps(fonts,ensure_ascii=False,indent=2),encoding='utf-8')
 doc=pdfium.PdfDocument(s['copy']);pages=[]
 for number in s['pages']:
  page=doc[number-1];w,h=page.get_size();bitmap=page.render(scale=1600/max(w,h));im=bitmap.to_pil();im.save(base/f"{s['id']}-p{number}-ref.png")
  tp=page.get_textpage();chars=[]
  for i in range(tp.count_chars()):
   box=tp.get_charbox(i)
   if box[2]>box[0] and box[3]>box[1]:chars.append({'index':i,'box':box})
  modes=[pdfium.raw.FPDFTextObj_GetTextRenderMode(ob.raw) for ob in page.get_objects() if ob.type==pdfium.raw.FPDF_PAGEOBJ_TEXT]
  pages.append({'page':number,'width':w,'height':h,'chars':chars,'text_modes':sorted(set(modes))});tp.close();page.close()
 doc.close();report.append({'id':s['id'],'pages':pages});(base/'reference.json').write_text(json.dumps(report),encoding='utf-8')
print('rendered',sum(len(x['pages']) for x in report),'pages')
