import json,collections,re
from pathlib import Path
import pypdfium2 as pdfium
import numpy as np
from PIL import Image
base=Path('D:/PDFBoard/tmp/usb-font-audit');m=json.loads((base/'selection.json').read_text(encoding='utf-8'));rows=[]
for s in m['samples']:
 source=pdfium.PdfDocument(s['copy']);out=pdfium.PdfDocument(base/(s['id']+'-export.pdf'));assert len(out)==len(s['pages'])
 for i,no in enumerate(s['pages']):
  p=source[no-1];q=out[i];pt=p.get_textpage();qt=q.get_textpage();a=pt.get_text_range();b=qt.get_text_range();ca=collections.Counter(c for c in a if not c.isspace());cb=collections.Counter(c for c in b if not c.isspace());lost=sum((ca-cb).values());w,h=q.get_size();im=q.render(scale=1600/max(w,h)).to_pil().convert('RGB');im.save(base/f"{s['id']}-p{no}-export.png");ar=np.asarray(im).astype(int);blue=int(((ar[:,:,2]>150)&(ar[:,:,0]<80)&(ar[:,:,1]<120)).sum())
  row={'id':s['id'],'page':no,'source_chars':sum(ca.values()),'export_chars':sum(cb.values()),'missing_chars':lost,'same_size':all(abs(a-b)<.1 for a,b in zip(p.get_size(),q.get_size())),'blue_pixels':blue};rows.append(row)
  if lost or not row['same_size'] or blue<100:print(row)
  pt.close();qt.close();p.close();q.close()
 source.close();out.close()
(base/'export-verification.json').write_text(json.dumps(rows,indent=2));print('verified',len(rows),'pages; text missing:',sum(r['missing_chars'] for r in rows))
