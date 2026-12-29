import math,random
from pathlib import Path
r=random.Random(18)
c='#70ddd9';a='#ffb16d';fg='#e9edf0';mut='#a8b5c1';dim='#39434e'
s=[]
def add(t):s.append(t)
def box(x,y,w,h,f,rad=0,st='none'):add(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{f}" rx="{rad}" stroke="{st}" stroke-width=".65"/>')
def t(x,y,v,size=8,f=fg,align='middle',bold=0,sp=0):add(f'<text x="{x}" y="{y}" fill="{f}" font-family="DejaVu Sans" font-size="{size}" text-anchor="{align}" font-weight="{700 if bold else 400}" letter-spacing="{sp}">{v}</text>')
def path(d,f=dim,w=.6,o=1):add(f'<path d="{d}" fill="none" stroke="{f}" stroke-width="{w}" opacity="{o}" stroke-linecap="round"/>')
def line(x,y,u,v,*q):path(f'M{x} {y}L{u} {v}',*q)
def dot(x,y,r,f,st='none',w=.7):add(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{f}" stroke="{st}" stroke-width="{w}"/>')
def knob(x,y,l,k):
 t(x,y-14,l,8.1,fg,'middle',1)
 for i in range(13):
  v=math.radians(-138+i*23)
  def pt(rad):return x+math.sin(v)*rad,y-math.cos(v)*rad
  line(*pt(10.5),*pt(11.5),c if i==6 else '#53606e',.75)
def jack(x,y,l,col=mut):
 t(x,y+17,l,6.9,fg,'middle',1)
box(0,0,600,380,'#17191e',2,'#646d76')
for x in [6,594]:
 for y in [6,374]:dot(x,y,2,'#8b959e');line(x-1.3,y+.4,x+1.3,y-.4,'#242931')
t(14,27,'ANN',21,fg,'start',1,.5);t(77,26,'RESERVOIR',17,c,'start',1,1.4);t(224,25,'08',10,c,'end',1)
t(15,41,'NONLINEAR NEURAL REVERBERATION',7.1,mut,'start',1,1.1)
line(236,14,236,366)
box(12,51,213,274,'#080d12',4,dim)
for i,x in enumerate([52,118,184]):t(x,66,'LAYER 0'+str(i+1),7.3,mut,'middle',1)
for i in range(8):dot(24,81+i*20,1,c);dot(212,81+i*20,1,c)
path('M24 81V239H212V81',a,.95,.9);path('M109 236L103 239L109 242',a,1.1)
box(122,232,58,13,'#080d12')
line(22,250,215,250)
t(15,354,'ACTIVATION',6.6,mut,'start')
line(71,346,121,346);line(96,333,96,359)
t(133,354,'MEAN',6.6,mut,'start')
t(223,354,'RT60 NOM.',6.6,mut,'end')
t(119,372,'ARTIFICIAL NOISE NETWORK',6.6,'#93a2af','middle',1,1.35)
for i,(group,labels,values) in enumerate([('MEMORY','MEAN SPREAD DRIFT RATE',[7,8,2,3]),('DECAY','RT60 REGEN DAMP LOW-LOSS',[8,6,4,2]),('NEURAL','DRIVE NONLIN BIAS COUPLING',[5,8,6,3]),('ROUTING','DIFFUSION MUTATION DEPTH ROTATE',[10,3,12,6])]):
 y=34+i*47
 t(247,y-2,group,7.4,c,'start',1,.3)
 line(247,y+6,289,y+6,dim)
 for j,l in enumerate(labels.split()):knob(320+j*60,y,l,values[j])
line(541,12,541,189)
knob(566,34,'MIX',8);knob(566,81,'OUTPUT',6)
for i,l in enumerate(['ACT','W SEED','D SEED','MUTATE','FREEZE','EXCITE','CLEAR']):
 x=267+43*i;y=212
 t(x,y-11,l,7.35,fg,'middle',1)
for x,y,l,col in [(566,128,'FREEZE',mut),(566,175,'GENOME',c)]:
 t(x,y-14,l,7,mut)
t(566,201,'DAMP CV',7.35,fg,'middle',1);jack(566,212,'')
for y,label in [(241,'AUDIO IN'),(307,'AUDIO OUT')]:
 line(247,y-11,586,y-11);t(248,y,label,7.5,c,'start',1,.5)
t(319,241,'CV   /   TRIGGER',7.5,mut,'start',1,.5)
for i,l in enumerate(['L/M','R','MEAN','SPRD','RT60','REGEN','DRV','N-LIN','DIFF','MUT','FRZ','EXC','CLR']):jack(258+i*26.2,261,l,c if i<2 else mut)
line(298,246,298,282)
t(358,307,'OCTOPHONIC',7.5,c,'start',1,.5);t(586,307,'POLYPHONIC',7.5,c,'end',1,.5)
for i,l in enumerate(['L','R','Σ']+[str(k+1) for k in range(8)]+['8 CH']):jack(258+i*28.8,330,l,c if 3<=i<=10 else fg)
for x in [330,560]:line(x,314,x,350)
t(417,368,'24 DELAY LINES     /     3 × 8     /     FEEDBACK MATRIX 8 × 8',7,mut,'middle',1,.65)
Path('panel_sources/RESERVOIR.svg').write_text('<svg xmlns="http://www.w3.org/2000/svg" width="600" height="380" viewBox="0 0 600 380">'+''.join(s)+'</svg>')
