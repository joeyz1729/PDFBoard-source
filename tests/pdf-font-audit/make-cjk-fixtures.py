from pathlib import Path
import json,sys
from reportlab.pdfgen import canvas
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.cidfonts import UnicodeCIDFont
from reportlab.pdfbase.ttfonts import TTFont
from pypdf import PdfWriter, PdfReader
from pypdf.generic import DictionaryObject as D, NameObject as N, ArrayObject as A, NumberObject as I, TextStringObject as S, DecodedStreamObject as Stream
fontdir=Path(sys.argv[1]);out=Path(sys.argv[2]);out.mkdir(parents=True,exist_ok=False)
lines=['中文显示测试：椭圆与双曲线','已知点在曲线上，求切线方程。','简体：数学课堂，保存并重新打开。','繁體：數學課堂，儲存並重新開啟。','标点：（），。；：！？【】']
for name,family in [('gb1','STSong-Light'),('cns1','MSung-Light')]:
 pdfmetrics.registerFont(UnicodeCIDFont(family));c=canvas.Canvas(str(out/(name+'.pdf')),pagesize=(720,480));c.setFont(family,22)
 # CNS1's Unicode CMap does not encode all simplified characters. Use valid
 # traditional text so unmappable source text cannot masquerade as font loss.
 fixture_lines=lines if name=='gb1' else ['中文顯示測試：橢圓與雙曲線','已知點在曲線上，求切線方程。','繁體：數學課堂，儲存並重新開啟。','課堂講義：圓錐曲線與立體幾何。','標點：（），。；：！？【】']
 for j,line in enumerate(fixture_lines): c.drawString(36,420-j*55,line)
 c.setFont('Helvetica',20);c.drawString(36,100,'x^2/a^2 + y^2/b^2 = 1    1234567890');c.save()
 # Explicitly bind the correct collection's CMap; ReportLab's language default
 # can otherwise emit UniGB for MSung, which is an invalid CNS1 test fixture.
 writer=PdfWriter(clone_from=PdfReader(out/(name+'.pdf')))
 for ref in writer.pages[0]['/Resources']['/Font'].values():
  font=ref.get_object()
  if font.get('/Subtype')=='/Type0':font[N('/Encoding')]=N('/UniGB-UCS2-H' if name=='gb1' else '/UniCNS-UCS2-H')
 with (out/(name+'.pdf')).open('wb') as f:writer.write(f)
for family in ['Serif','Sans']:
 pdfmetrics.registerFont(TTFont('Ref'+family,str(fontdir/('PDFBoardCJK'+family+'.ttf'))))
 c=canvas.Canvas(str(out/('embedded-'+family.lower()+'.pdf')),pagesize=(720,480));c.setFont('Ref'+family,22)
 for j,line in enumerate(lines):c.drawString(36,420-j*55,line)
 c.setFont('Helvetica',20);c.drawString(36,100,'x^2/a^2 + y^2/b^2 = 1    1234567890');c.save()
# Unknown unembedded CID font, with trustworthy Unicode mapping. No installed
# font has this family; this is a portable missing-font reproduction fixture.
w=PdfWriter();page=w.add_blank_page(720,480)
chars=sorted(set(''.join(lines)));mapping={ch:i+1 for i,ch in enumerate(chars)}
cmap='/CIDInit /ProcSet findresource begin\n12 dict begin\nbegincmap\n/CIDSystemInfo << /Registry (Adobe) /Ordering (UCS) /Supplement 0 >> def\n/CMapName /TestUnicode def\n/CMapType 2 def\n1 begincodespacerange\n<0000> <FFFF>\nendcodespacerange\n'+str(len(chars))+' beginbfchar\n'+''.join(f'<{mapping[ch]:04X}> <{ord(ch):04X}>\n' for ch in chars)+'endbfchar\nendcmap\nCMapName currentdict /CMap defineresource pop\nend end'
s=Stream();s.set_data(cmap.encode());u=w._add_object(s)
name=N('/PDFBoardMissingChineseTest')
fd=w._add_object(D({N('/Type'):N('/FontDescriptor'),N('/FontName'):name,N('/Flags'):I(4),N('/FontBBox'):A([I(0),I(-200),I(1000),I(900)]),N('/ItalicAngle'):I(0),N('/Ascent'):I(900),N('/Descent'):I(-200),N('/CapHeight'):I(700),N('/StemV'):I(80)}))
child=w._add_object(D({N('/Type'):N('/Font'),N('/Subtype'):N('/CIDFontType2'),N('/BaseFont'):name,N('/CIDSystemInfo'):D({N('/Registry'):S('Adobe'),N('/Ordering'):S('Identity'),N('/Supplement'):I(0)}),N('/FontDescriptor'):fd,N('/DW'):I(1000)}))
f=w._add_object(D({N('/Type'):N('/Font'),N('/Subtype'):N('/Type0'),N('/BaseFont'):name,N('/Encoding'):N('/Identity-H'),N('/DescendantFonts'):A([child]),N('/ToUnicode'):u}))
page[N('/Resources')]=D({N('/Font'):D({N('/F1'):f})})
s=Stream();s.set_data(('BT /F1 22 Tf\n'+''.join('1 0 0 1 36 '+str(420-j*55)+' Tm <'+''.join(f'{mapping[ch]:04X}' for ch in line)+'> Tj\n' for j,line in enumerate(lines))+'ET').encode());page[N('/Contents')]=w._add_object(s)
with (out/'identity.pdf').open('wb') as f:w.write(f)
print('Created',len(list(out.glob('*.pdf'))),'synthetic fixtures')
