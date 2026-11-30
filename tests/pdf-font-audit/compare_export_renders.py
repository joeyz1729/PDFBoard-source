import json,math
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw
base=Path('D:/PDFBoard/tmp/usb-font-audit');refs=json.loads((base/'reference.json').read_text());results=[]
for doc in refs:
 for page in doc['pages']:
  stem=f"{doc['id']}-p{page['page']}";ap=base/(stem+'-export.png')
  if not ap.exists():continue
  app=Image.open(ap).convert('RGB');ref=Image.open(base/(stem+'-ref.png')).convert('RGB').resize(app.size)
  aa=np.asarray(app).min(axis=2)<160;rr=np.asarray(ref).min(axis=2)<160;w,h=app.size;missing=[];checked=0
  for ch in page['chars']:
   l,b,r,t=ch['box'];x0=max(0,int(l/page['width']*w)-2);x1=min(w,math.ceil(r/page['width']*w)+2);y0=max(0,int((page['height']-t)/page['height']*h)-2);y1=min(h,math.ceil((page['height']-b)/page['height']*h)+2)
   if x1<=x0 or y1<=y0:continue
   rc=int(rr[y0:y1,x0:x1].sum());ac=int(aa[y0:y1,x0:x1].sum())
   if rc<8:continue
   checked+=1
   if ac<rc*.22:missing.append({'index':ch['index'],'rect':[x0,y0,x1,y1],'ratio':round(ac/rc,3)})
  results.append({'id':doc['id'],'page':page['page'],'checked':checked,'suspects':missing,'ink_ratio':round(float(aa.sum()/max(1,rr.sum())),3),'text_modes':page['text_modes']})
(base/'export-visual-comparison.json').write_text(json.dumps(results,indent=2))
print('pages',len(results),'glyph regions',sum(x['checked'] for x in results))
for r in results:
 if len(r['suspects'])>0 or r['ink_ratio']<.8:print(r['id'],r['page'],'suspects',len(r['suspects']),'ink ratio',r['ink_ratio'],'modes',r['text_modes'])
# One actual application page per file, for overview review.
for start in range(0,30,3):
 sheet=Image.new('RGB',(1800,840),'#eeeeee');draw=ImageDraw.Draw(sheet)
 for j in range(3):
  id=f'{start+j+1:02}';rs=[r for r in results if r['id']==id]
  if not rs:continue
  r=max(rs,key=lambda x:len(x['suspects']));im=Image.open(base/f"{id}-p{r['page']}-export.png");im.thumbnail((595,810));sheet.paste(im,(600*j+(600-im.width)//2,30));draw.text((600*j+15,8),f"Sample {id} / page {r['page']}",fill='black')
 sheet.save(base/f'export-overview-{start//3+1:02}.png')
