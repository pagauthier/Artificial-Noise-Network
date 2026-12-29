from pathlib import Path
import subprocess,math,random
R=Path(__file__).resolve().parents[1]
def text(x,y,v,z=9,c='#e3e6ed',a='middle'):
 return f'<text x="{x}" y="{y}" fill="{c}" text-anchor="{a}" font-family="DejaVu Sans" font-size="{z}" font-weight="bold">{v}</text>'
def rect(x,y,w,h,c='#090d12'):
 return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="3" fill="{c}"/>'
def line(x,y,X,Y,c='#39404a',sw=.7,o=1):
 return f'<path d="M{x} {y}L{X} {Y}" stroke="{c}" stroke-width="{sw}" opacity="{o}"/>'
def dot(x,y,r,c):
 return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}"/>'
def svg(w,h,s):return f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">{s}</svg>'
def part(x,y,name):
 s=(R/'res'/(name+'.svg')).read_text().split('>',1)[1].split('</svg>')[0]
 d={'Knob':8.5,'Button0':4,'Port':8}[name]
 return f'<g transform="translate({x-d} {y-d})">{s}</g>'
def row(labels,x,y,dx,kind,z=9):
 global s,p
 for i,l in enumerate(labels.split()):
  xx=x+i*dx;s+=text(xx,y-(10 if kind=='Button0' else 14),l,z);p+=part(xx,y,kind)
def render(f,out,*args):
 subprocess.run(['inkscape',str(f),'--export-filename='+str(out),*args],check=True,stderr=subprocess.DEVNULL)
allpanels=[]
for k,name in enumerate(['SPECTRAL','TEMPORAL','FEATURE','RECURRENT','GENOME']):
 g=k==4;w=210 if g else 390;c=['#f05c64','#edb361','#72d3b2','#ba9af0','#e4e8ef'][k]
 x,y,b=(6,68,92) if g else (10,65,150)
 mid=x+b/2
 s=rect(0,0,w,380,'#17191e')+text(x+3,26,'ANN',22,'#f1f3f6','start')+text(x+b-4,24,'0'+str(k+1),12,c,'end')+text(mid,49,name,15 if g else 18,c)+rect(x,57,b,274)+line(x+b+5,10,x+b+5,366)
 for a in [5,w-5]:
  for v in [5,375]:s+=dot(a,v,1.9,'#9fa3aa')+line(a-1,v,a+1,v)
 dy=18 if g else 20;dx=(b-20)/3;p=''
 for i,l in enumerate(['IN','H1','H2','OUT']):s+=text(x+10+i*dx,y+7*dy+25,l,7 if g else 8)
 cy=y+(212 if g else 227);h=26 if g else 29
 s+=line(x+5,cy-h-29,x+b-5,cy-h-29)+text(mid,344,'+  COLOR    −  GREY',7 if g else 9,c)
 s+=text(mid,361,'LINKED ANN' if g else 'ACTIVATION  /  ACT',8)
 rng=random.Random(42)
 for j in range(192):
  i=j%8;l=j//64;n=j//8%8;v=rng.uniform(-.38,.38)+(.65 if n==i else 0)
  p+=line(x+10+l*dx,y+10+i*dy,x+10+(l+1)*dx,y+10+n*dy,c if v>0 else '#b9c6dc',.25+1.85*abs(v),.055+.85*abs(v))
 for j in range(32):p+=dot(x+10+j//8*dx,y+10+j%8*dy,rng.uniform(2.4,3.4),c)
 p+=text(mid,cy-h-10,['Tanh','Sine','Sigmoid ±','Fold','Fold'][k],12,c)+line(x+7,cy,x+b-7,cy)+line(mid,cy-h,mid,cy+h)
 for j in range(161):
  u=j/20-4;v=[math.tanh(u),math.sin(u),math.tanh(u/2),1-abs((u+1)%4-2),1-abs((u+1)%4-2)][k]
  point=(x+7+(b-14)*j/160,cy-h*v/1.1)
  if j:p+=line(*last,*point,c,1.6)
  last=point
 if g:
  row('MORPH MUTATE',131,49,51,'Knob');row('SLEW DENSITY',131,102,51,'Knob');row('TARGET',131,155,51,'Knob')
  s+=text(182,141,'LINK',9,c);p+=dot(182,155,2,'#69dcaf')
  row('CAP-A CAP-B',131,210,51,'Button0');row('MUTATE SEED',131,247,51,'Button0');row('RESTORE',131,284,51,'Button0')
  row('MORPH AMT TRIG',121,333,34,'Port',7.6);s+=text(156,362,'← ANN ON LEFT',9,c)
 else:
  row('DRIVE COUPLING BIAS MIX',201,45,53,'Knob',8.6)
  row(['SHIFT WIDTH RECON SPREAD','TIME WARP FEEDBACK DAMP','RESPONSE TRANSIENT MEMORY SPREAD','RECUR MEMORY DAMP SPREAD'][k],201,92,53,'Knob',8.1)
  row('MUTATION OUTPUT',201,139,53,'Knob',8.5)
  if k==3:row('EXCITE',307,139,0,'Button0');row('TRIG',360,139,0,'Port')
  else:s+=text(332,126,'INTERNAL INPUTS',8,c)+text(332,138,['63 Hz – 8 kHz','T0 – T7','RAW  ENV  TRANS  DIFF'][k],7.6)+text(332,149,['8 BANDS','8 TAPS','LOW  MID  HIGH  MEM'][k],7.6)
  row('ACT SEED MUTATE RESET',201,181,53,'Button0')
  s+=line(175,194,380,194)+text(278,205,'CV   /   TRIGGER',8,c)
  for i,l in enumerate(('DRIVE LINK BIAS MUT '+['SHIFT WIDE','TIME DAMP','RESP WIDE','RECUR WIDE'][k]).split()):
   xx=193+i*35;s+=text(xx,247,'COUP' if l=='LINK' else 'SPRD' if l=='WIDE' else l,8);p+=part(xx,227,'Port')
  s+=line(175,255,380,255)+text(198,269,'IN',10)+text(300,269,'SPATIAL OUTPUTS',10,c)+text(198,304,'MONO',8)+text(198,352,'Σ MONO',9,c)
  p+=part(198,283,'Port')+part(198,331,'Port')
  for i in range(8):
   xx=239+i%4*41;yy=283+i//4*48;s+=dot(xx,yy,9,c)+text(xx,yy+21,str(i+1),10);p+=part(xx,yy,'Port')
  s+=text(278,371,'ARTIFICIAL NOISE NETWORK',8,'#9da6b1')
 src=R/'panel_sources'/(name+'.svg');src.write_text(svg(w,380,s))
 render(src,R/'res'/src.name,'--export-text-to-path','--export-plain-svg')
 allpanels.append(s+p)
layout=[(0,0),(400,0),(0,390),(400,390),(800,390)]
sheet=rect(0,0,1010,770,'#30343a')+''.join(f'<g transform="translate({x} {y})">{p}</g>' for (x,y),p in zip(layout,allpanels))
sheet+=text(905,158,'ANN',40)+text(905,194,'2.2   /   CORE',18)+text(905,225,'26 HP   +   14 HP',13)
(R/'ANN_preview.svg').write_text(svg(1010,770,sheet))
render(R/'ANN_preview.svg',R/'ANN_preview.png','--export-width=2020')
