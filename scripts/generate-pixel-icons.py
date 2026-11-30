"""Author PDFBoard's 24px multi-tone pixel icons; standard library only.
Run from any directory. SVG resources are committed; builds do not run this script.
"""
from pathlib import Path
OUT = Path(__file__).resolve().parents[1] / 'resources' / 'pdfboard'
I='#334155'; P='#faf9f5'; C='#f0eee6'; O='#d97757'; L='#edb49b'; S='#899783'; T='#c4b79f'; G='#c5a466'
class Icon:
    def __init__(self): self.p={}
    def rect(self,x,y,w,h,c):
        for a in range(x,x+w):
            for b in range(y,y+h):
                if 0<=a<24 and 0<=b<24:self.p[a,b]=c
        return self
    def line(self,pts,c=I,w=2):
        for (x,y),(u,v) in zip(pts,pts[1:]):
            n=max(abs(u-x),abs(v-y))
            for j in range(n+1):self.rect(round(x+(u-x)*j/max(n,1)),round(y+(v-y)*j/max(n,1)),w,w,c)
        return self
    def poly(self,pts,c):
        for y in range(24):
            xs=[]
            for (x1,y1),(x2,y2) in zip(pts,pts[1:]+pts[:1]):
                if min(y1,y2)<=y+.5<max(y1,y2):xs.append(x1+(y+.5-y1)*(x2-x1)/(y2-y1))
            xs.sort()
            for a,b in zip(xs[::2],xs[1::2]):
                for x in range(24):
                    if a<=x+.5<b:self.p[x,y]=c
        return self
    def box(self,x,y,w,h,fill=C):
        return self.rect(x,y,w,h,I).rect(x+2,y+2,w-4,h-4,fill)
    def save(self,name):
        paths={}
        for (x,y),c in sorted(self.p.items()):paths[c]=paths.get(c,'')+f'M{x} {y}h1v1h-1z'
        body=''.join(f'<path fill="{c}" d="{d}"/>' for c,d in paths.items())
        (OUT/(name+'.svg')).write_text('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" shape-rendering="crispEdges">'+body+'</svg>\n',encoding='utf-8')
def page():return Icon().poly([(4,2),(15,2),(21,8),(21,22),(4,22)],I).poly([(6,4),(14,4),(14,10),(19,10),(19,20),(6,20)],P).poly([(16,5),(19,8),(16,8)],O)
a=Icon().poly([(2,22),(4,13),(16,1),(23,8),(11,20)],I).poly([(6,13),(15,4),(20,9),(11,18)],O).line([(7,13),(15,5)],L,1).poly([(4,19),(6,14),(10,18)],T).rect(3,20,2,2,I).poly([(17,3),(21,7),(19,9),(15,5)],S);a.save('pencil')
a=Icon().poly([(2,14),(12,4),(17,4),(23,10),(12,21),(8,21)],I).poly([(5,14),(9,10),(15,16),(11,19),(8,19)],C).poly([(11,8),(13,6),(16,6),(20,10),(16,14)],O).line([(14,6),(18,10)],L,1).rect(14,21,9,2,T);a.save('eraser')
a=Icon().poly([(2,11),(5,11),(7,13),(7,4),(9,4),(9,2),(12,2),(12,4),(15,4),(15,6),(18,6),(18,8),(21,8),(21,17),(19,20),(16,22),(10,22),(7,19),(2,15)],I).poly([(4,13),(8,17),(9,17),(9,6),(10,6),(10,4),(11,4),(11,14),(13,14),(13,6),(14,6),(14,14),(16,14),(16,8),(17,8),(17,14),(19,14),(19,10),(20,10),(19,17),(17,20),(11,20),(8,17),(4,15)],C).rect(11,18,7,2,S);a.save('hand-stop')
a=Icon().line([(7,3),(16,3),(21,7),(21,12),(17,16),(7,16),(3,12),(3,7),(7,3)],O,2).line([(7,14),(5,18),(7,21),(11,21),(13,19)],I,2).rect(10,3,5,1,L);a.save('lasso')
a=Icon().poly([(2,17),(12,7),(17,12),(7,22)],I).poly([(5,17),(12,10),(14,12),(7,19)],S).rect(9,13,2,2,P).line([(17,2),(17,5)],O).line([(21,4),(19,6)],O).rect(20,9,3,2,O).rect(13,2,2,2,L);a.save('laser')
a=Icon().poly([(3,15),(14,4),(21,11),(10,22),(3,22),(5,18)],I).poly([(6,15),(14,7),(18,11),(10,19)],G).line([(8,13),(14,7)],C,1).rect(4,20,5,2,O);a.save('highlight')
a=Icon().poly([(2,5),(9,5),(12,8),(22,8),(22,21),(2,21)],I).poly([(4,7),(8,7),(11,10),(20,10),(20,19),(4,19)],O).rect(6,11,12,2,L).rect(4,17,16,2,T);a.save('folder')
a=page().rect(9,13,8,2,S).rect(12,10,2,8,S);a.save('file-plus')
a=Icon().box(2,2,15,17,T).box(7,7,15,16,P).rect(10,11,9,2,O).rect(10,15,7,2,T);a.save('copy')
a=Icon().box(4,4,17,19,P).box(8,2,9,5,S).rect(8,10,9,2,O).rect(8,14,9,2,T).rect(8,18,6,2,T);a.save('clipboard')
a=Icon().box(2,3,21,19,P).poly([(4,18),(10,10),(15,16),(18,13),(21,17),(21,20),(4,20)],S).rect(15,7,3,3,O);a.save('photo')
a=Icon().box(5,7,14,16,C).rect(3,5,18,2,O).rect(8,2,8,3,I).rect(9,10,2,9,T).rect(14,10,2,9,T);a.save('trash')
a=Icon().box(2,3,21,19,P).rect(4,5,5,15,S).rect(11,7,9,2,T).rect(11,11,7,2,O);a.save('layout-sidebar')
a=Icon().poly([(5,2),(5,22),(10,17),(14,23),(18,21),(14,14),(22,14)],I).poly([(7,6),(17,12),(11,12),(15,20),(14,20),(10,14),(7,17)],P).rect(7,7,2,6,O);a.save('pointer')
a=Icon().poly([(7,2),(18,2),(16,6),(16,11),(21,16),(4,16),(9,11),(9,6)],I).rect(10,4,5,7,O).poly([(10,12),(15,12),(18,14),(7,14)],L).rect(11,16,2,7,I);a.save('pin')
a=Icon().line([(3,17),(7,6),(10,4),(12,7),(9,17),(12,19),(17,7),(20,6),(21,9),(19,17),(22,16)],O,2);a.save('scribble')
a=Icon().line([(4,19),(19,4)],I,2).rect(3,18,4,4,O).rect(18,3,4,4,S);a.save('line')
a=Icon().box(3,3,19,19,C).rect(3,3,5,3,O);a.save('square')
for name,pts in [('circle',[(8,2),(16,2),(16,4),(20,4),(20,8),(22,8),(22,16),(20,16),(20,20),(16,20),(16,22),(8,22),(8,20),(4,20),(4,16),(2,16),(2,8),(4,8),(4,4),(8,4)]),('oval',[(7,5),(17,5),(17,7),(21,7),(21,10),(23,10),(23,14),(21,14),(21,17),(17,17),(17,19),(7,19),(7,17),(3,17),(3,14),(1,14),(1,10),(3,10),(3,7),(7,7)])]:
    a=Icon().poly(pts,C).line(pts+[pts[0]],I,1).line(pts[:3],O,2);a.save(name)
for name,right in [('arrow-back-up',False),('arrow-forward-up',True)]:
    pts=[(8,4),(3,9),(8,14)]; tail=[(4,9),(15,9),(20,14),(20,18),(17,21)]
    if right:pts=[(23-x,y) for x,y in pts];tail=[(23-x,y) for x,y in tail]
    Icon().line(tail,O,2).line(pts,I,2).save(name)
for name,pts in {'chevron-down':[(5,8),(11,14),(17,8)],'chevron-up':[(5,14),(11,8),(17,14)],'chevron-left':[(14,5),(8,11),(14,17)],'chevron-right':[(8,5),(14,11),(8,17)]}.items():Icon().line(pts,I,2).save(name)
Icon().line([(4,11),(9,16),(19,6)],I,2).save('check')
Icon().rect(9,9,6,6,I).save('dot')
Icon().rect(4,11,16,2,S).rect(11,4,2,16,S).save('plus')
a=Icon().rect(4,20,16,2,T).line([(11,3),(11,15)],I,2).line([(6,10),(11,15),(16,10)],O,2);a.save('minimize')
a=Icon()
for pts in [[(2,8),(2,2),(8,2)],[(15,2),(21,2),(21,8)],[(21,15),(21,21),(15,21)],[(8,21),(2,21),(2,15)]]:a.line(pts,I,2)
a.rect(8,8,8,8,S);a.save('maximize')
a=Icon().rect(2,4,2,17,S).rect(21,4,2,17,S).line([(5,12),(18,12)],I,2).line([(8,8),(4,12),(8,16)],O,2).line([(15,8),(19,12),(15,16)],O,2);a.save('fit-width')
a=Icon()
for pts in [[(2,7),(2,2),(7,2)],[(16,2),(21,2),(21,7)],[(21,16),(21,21),(16,21)],[(7,21),(2,21),(2,16)]]:a.line(pts,I,2)
a.rect(6,11,12,2,O);a.save('scan')
for name,plus in [('zoom-in',True),('zoom-out',False)]:
    pts=[(7,2),(13,2),(18,7),(18,13),(13,18),(7,18),(2,13),(2,7)]
    a=Icon().poly(pts,C).line(pts+[pts[0]],I,2).line([(17,17),(21,21)],O,3).rect(6,9,9,2,S)
    if plus:a.rect(9,6,2,9,S)
    a.save(name)
a=Icon().line([(8,13),(20,2)],I,2).line([(8,9),(20,20)],I,2).box(2,4,8,8,O).box(2,15,8,8,S).rect(10,11,2,2,T);a.save('cut')
