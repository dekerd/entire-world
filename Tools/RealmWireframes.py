from pathlib import Path
import math, random
from reportlab.pdfgen.canvas import Canvas
from reportlab.pdfbase import pdfmetrics as fm
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.colors import HexColor
for n,font in [('r','malgun'),('b','malgunbd'),('g','georgiab'),('i','georgiai')]:
 fm.registerFont(TTFont(n,'C:/Windows/Fonts/'+font+'.ttf'))
P=Path('output/pdf')
P.mkdir(parents=True,exist_ok=True)
W,H=1380,848
c=Canvas(str(P/'Entire-World-Wireframes.pdf'),pagesize=(W,H),pageCompression=1)
c.setTitle('Entire World   /   화면 설계 초안 08')
c.setAuthor('Entire World')
ink='#172E35'; slate='#425C60'; gray='#698182';soft='#CCD6CF'; bg='#F4F3EC'; wh='#FEFDF7'; mint='#CDE6DD';teal='#12695E';red='#A34534';rose='#F3D8CA'; gold='#DDA84E';sand='#F5E5BF';fog='#879695'
def color(s):return HexColor(s)
def txt(x,y,s,n=17,col=ink,a='l',f='r',limit=0):
 s=str(s)
 if limit and fm.stringWidth(s,f,n)>limit:
  n=limit*n/fm.stringWidth(s,f,n)
  if n<12:print('small',s,n)
 c.setFont(f,n);c.setFillColor(color(col))
 getattr(c,dict(l='drawString',m='drawCentredString',r='drawRightString')[a])(x,-y-n*.335,s)
def box(x,y,w,h,fill=wh,edge=None,r=0,l=1):
 if fill:c.setFillColor(color(fill))
 if edge:c.setStrokeColor(color(edge))
 c.setLineWidth(l);c.roundRect(x,-y-h,w,h,r,stroke=bool(edge),fill=bool(fill))
def circ(x,y,r,fill=wh,edge=None,l=1):
 if fill:c.setFillColor(color(fill))
 if edge:c.setStrokeColor(color(edge))
 c.setLineWidth(l);c.circle(x,-y,r,stroke=bool(edge),fill=bool(fill))
def ln(x,y,X,Y,col=slate,w=1,d=False):
 c.setStrokeColor(color(col));c.setLineWidth(w);c.setDash([5,5] if d else []);c.line(x,-y,X,-Y);c.setDash([])
def poly(pts,fill,edge=None,w=1):
 p=c.beginPath();p.moveTo(pts[0][0],-pts[0][1])
 for x,y in pts[1:]:p.lineTo(x,-y)
 p.close()
 if fill:c.setFillColor(color(fill))
 if edge:c.setStrokeColor(color(edge))
 c.setLineWidth(w);c.drawPath(p,stroke=bool(edge),fill=bool(fill))
def gem(x,y,r,col=gold,e=ink):poly([(x,y-r),(x+r,y),(x,y+r),(x-r,y)],col,e,1.4)
def arrow(x,y,X,Y,col=teal,d=False):
 ang=math.atan2(Y-y,X-x);ln(x,y,X,Y,col,2.5,d)
 poly([(X,Y)]+[(X-13*math.cos(ang+i),Y-13*math.sin(ang+i)) for i in (-.42,.42)],col)
def bar(x,y,w,v,col=teal,base=soft,h=6):
 box(x,y,w,h,base);box(x,y,w*v,h,col)
def b(x,y,w,s,act=True,h=39):
 box(x,y,w,h,teal if act else wh,teal,4)
 txt(x+w/2,y+h/2,s,17,wh if act else teal,'m','b',w-14)
def cap(x,y,w,s,col=ink):
 box(x-w/2,y-16,w,32,col,None,4);txt(x,y,s,15,wh,'m','b',w-10)
def badge(x,y,v):
 circ(x,y,13,gold,ink,1.2);txt(x,y,v,15,ink,'m','g')
def ico(x,y,k,col=ink,s=1):
 c.saveState();c.translate(x,-y);c.scale(s,s)
 if k=='coin':
  for Y in (5,0,-5):box(-10,Y-3,20,7,gold,col,3)
 elif k=='book':
  for m in [-1,1]:poly([(0,-6),(m*10,-9),(m*10,6),(0,9)],wh,col)
 elif k=='sun':
  circ(0,0,6,gold,col)
  for i in range(8):
   u,v=math.cos(i*.7854),math.sin(i*.7854);ln(u*8,v*8,u*12,v*12,col,1.6)
 elif k=='cup':
  poly([(-9,-10),(9,-10),(6,1),(0,5),(-6,1)],gold,col);ln(0,4,0,10,col,2);ln(-6,10,6,10,col,2)
  for m in [-1,1]:ln(m*8,-7,m*13,-7,col,2);ln(m*13,-7,m*7,0,col,2)
 elif k=='blade':
  for m in [-1,1]:ln(m*9,-10,-m*10,10,col,2.6);ln(-m*10,1,-m*2,10,col,2)
 elif k=='shield':poly([(-10,-8),(0,-11),(10,-8),(9,4),(0,12),(-9,4)],mint,col,1.4);ln(0,-8,0,9,col,1.7)
 elif k=='menu':
  for j in (-6,0,6):ln(-10,j,10,j,col,2)
 elif k=='x':ln(-7,-7,7,7,col,2);ln(-7,7,7,-7,col,2)
 elif k=='scroll':
  box(-6,-9,12,18,rose,col,2);ln(-9,-9,9,-9,col,2);ln(-9,9,9,9,col,2);gem(0,0,3,col)
 else:gem(0,0,11,mint,col);ln(0,-10,3,0,col);ln(3,0,0,10,col)
 c.restoreState()
def hero(x,y,r=28,alt=False,sel=False):
 C=teal if not alt else slate
 if sel:circ(x,y,r+5,gold,ink,1.2)
 circ(x,y,r,wh,ink,1.6);circ(x,y,r*.88,mint if not alt else soft)
 poly([(x-r*.75,y+r*.53),(x-r*.34,y+r*.19),(x+r*.28,y+r*.15),(x+r*.75,y+r*.53),(x+r*.36,y+r*.81),(x-r*.36,y+r*.81)],C)
 circ(x,y-r*.13,r*.43,C);poly([(x-r*.48,y-r*.23),(x-r*.23,y-r*.66),(x+r*.37,y-r*.57),(x+r*.49,y-r*.16)],C)
 if alt:poly([(x-r*.5,y+r*.25),(x,y-r*.78),(x+r*.6,y+r*.34)],C)
 ln(x-r*.12,y+r*.12,x+r*.3,y-r*.09,wh,1.2)
def castle(x,y,s=1,enemy=False):
 C=red if enemy else teal
 c.saveState();c.translate(x,-y);c.scale(s,s)
 for X,h,w in [(0,62,41),(-32,37,19),(32,37,19)]:
  box(X-w/2,-h,w,h,wh,ink,2,1.6);poly([(X-w*.65,-h),(X,-h-w*.67),(X+w*.65,-h)],C,ink)
  for j in ([-9,0,9] if X==0 else [0]):box(X+j-1.7,-h+7,3.4,8,ink)
 box(-22,-26,44,26,soft,ink,1,1.5);box(-8,-19,16,20,ink,None,6)
 ln(0,-86,0,-113,ink,1.8);poly([(0,-112),(27,-105),(0,-98)],C,ink)
 ln(-51,1,51,1,slate,2)
 c.restoreState()
def soldier(x,y,s=1,enemy=False,staff=False):
 c.saveState();c.translate(x,-y);c.scale(-s if enemy else s,s)
 C=red if enemy else teal
 ln(-4,-12,-7,0,ink,4);ln(4,-12,7,0,ink,4)
 poly([(-7,-28),(6,-28),(10,-9),(-11,-9)],C,ink)
 circ(0,-33,6,wh,ink);poly([(-7,-35),(-2,-43),(7,-39),(8,-34)],C,ink)
 ln(11,-7,17,-40,ink,2)
 if staff:gem(17,-41,5,gold)
 else:poly([(14,-39),(19,-49),(20,-38)],wh,ink);ico(8,-18,'shield',ink,.72)
 c.restoreState()
def unit(x,y,s,count=0,enemy=False,staff=False):
 box(x-29,y-36,58,72,rose if enemy else wh,red if enemy else slate,4);soldier(x-3,y+22,1.08,enemy,staff)
 if count:cap(x+16,y+29,35,count,red if enemy else ink)
 if s:txt(x,y+61,s,15,ink,'m','b')
def fieldBase():
 box(0,0,1000,562.5,'#DFE6DA')
 rng=random.Random(51)
 for i in range(85):
  x=rng.randrange(0,1000); y=rng.randrange(0,555)
  for j in range(3):ln(x+4*j,y,x+4*j-2,y-4,'#B9CBB9',1)
 for x,y in [(120,135),(95,305),(286,94),(416,382),(516,148),(776,422),(925,168),(697,235)]:
  for i in range(11):
   a=x+rng.randint(-52,42);z=y+rng.randint(-27,35)
   ln(a,z,a,z-10,slate);poly([(a-9,z-5),(a,z-31),(a+9,z-5)],'#A7C1AC',slate,.8)
 for w,col in [(36,'#88B7B5'),(31,'#BBD7D6')]:
  p=c.beginPath();p.moveTo(752,0);p.curveTo(580,-195,941,-226,628,-349);p.curveTo(528,-386,613,-447,452,-564)
  c.setStrokeColor(color(col));c.setLineWidth(w);c.drawPath(p)
def target(x,y,r=13):
 circ(x,y,r,None,red,2.6)
 for u,v in ((1,0),(-1,0),(0,-1),(0,1)):ln(x+u*(r-4),y+v*(r-4),x+u*(r+4),y+v*(r+4),red,2.8)
def top(back=False,show_wave=False,gold_now=162):
 box(16,15,344,40,wh,slate,6)
 for j,(k,v) in enumerate(zip(['coin','book','sun','scroll','gem'],[gold_now,2,1,0,3])):
  X=39+j*65+(9 if j else 0);ico(X,35,k);txt(X+17,35,v,17,ink,'l','b')
 if show_wave:
  box(735,15,197,40,ink,None,6);target(757,35,9)
  txt(779,35,'브랜포드',16,wh,'l','b');txt(918,35,'00:46',20,sand,'r','g')
 if back:b(812,15,120,'필드로' if back==True else back,False)
 else:
  box(580,15,142,40,wh,ink,6);ico(605,35,'shield');txt(631,35,'전선 편성',16,ink,'l','b')
 box(947,15,38,40,wh,slate,6);ico(966,35,'menu')
def mini(sel=False,dis=False,captured=False,start=False):
 box(15,432,209,116,ink,ink,6);box(21,438,197,104,fog)
 for x,y,r in [(116,488,28)]+([] if start else [(81,459,14)])+([(160,499,23)] if dis else []):circ(x,y,r,soft)
 for x,y in ([(116,488)] if start else [(116,488),(81,459)]):box(x-4,y-4,9,9,teal,wh)
 if dis:box(154,499,9,9,teal if captured else red,wh)
 box(89,472,59,33,None,wh);gem(128,491,4,gold)
 for i in range(1 if start else 2):
  X=273+i*76;hero(X,507,30,i==1,sel and i==0)
  circ(X+21,529,11,ink);txt(X+21,529,1 if start else 8-2*i,13,wh,'m','b')
 if sel:cap(273,452,73,'레온')
def field(sel=False,site=False,dis=False,captured=False,start=False,overlay=False):
 fieldBase()
 if not dis:
  poly([(706,0),(739,126),(695,160),(760,260),(675,360),(742,455),(723,563),(1000,563),(1000,0)],fog)
  for x,y,r in [(716,72,69),(740,147,54),(792,241,62),(741,336,82),(747,423,44),(743,520,57)]:circ(x,y,r,fog)
 else:
  castle(834,284,1.13,not captured)
  if not captured:ico(834,311,'blade',red,1.1)
 castle(290 if dis else 420,290,1.17)
 if site:
  gem(630,230,32,wh,teal);ico(630,230,'cup',ink,1.4)
 if sel:
  arrow(526,327,613 if site else 652,265 if site else 345,teal,True)
  circ(510,328,23,None,teal,2.6)
 soldier(510,329,1.24)
 if sel:gem(510,251,7,gold)
 top(show_wave=not overlay);mini(sel,dis,captured,start)
 target(116,488,10)
 X=290 if dis else 420
 box(X-66,93,132,36,wh,red,5,1.7);target(X-43,111,9);txt(X+14,111,'브랜포드',17,red,'m','b')
 poly([(X-7,130),(X+7,130),(X,139)],red)

def dialog(title,x=186,y=104,w=628,h=357):
 box(x+5,y+6,w,h,slate,None,9);box(x,y,w,h,wh,ink,8,2)
 txt(x+28,y+34,title,23,ink,'l','b');ico(x+w-32,y+34,'x');ln(x+22,y+66,x+w-22,y+66,soft,1.3)


def landscape():
 box(0,0,1000,563,'#DCE8E4')
 circ(268,126,49,sand)
 for x in range(0,1040,130):
  poly([(x-150,350),(x+25,129+x%88),(x+190,350)],soft,gray)
 box(0,331,1000,232,'#B6CEBD')
 for x,s in [(105,.94),(238,1.55),(745,1.36),(901,1.07),(495,2.62)]:castle(x,351,s)
city_actions=[(23,'도시 상태'),(6,'유닛 상세'),(7,'테크트리'),(10,'병력 교체'),(24,'마법 학습'),(13,'성물 봉헌')]
def action_pos(visit):
 return list(zip([277,355,433,567,645,723] if visit else [422,500,578],city_actions))
def city_icon(x,y,id,scale=1):
 c.saveState();c.translate(x,-y);c.scale(scale,scale)
 guest=id in (10,24,13)
 C=teal if guest else ink
 circ(0,1.6,32,ink);circ(0,0,31,mint if guest else wh,teal if guest else ink,1.8)
 circ(0,0,27,None,teal if guest else gold,1.15)
 if id==23:
  poly([(-16,-4),(-16,-10),(-10,-10),(-10,-4),(-6,-4),(-6,-14),(6,-14),(6,-4),(10,-4),(10,-10),(16,-10),(16,12),(-16,12)],C)
  box(-3,3,6,10,wh,None,3)
  for xx in [-12,0,12]:box(xx-1.5,-1 if xx else -10,3,5,gold)
  ln(-18,14,18,14,C,2.2)
 if id==6:
  poly([(-13,-1),(-10,-10),(-3,-14),(6,-13),(13,-7),(14,12),(5,15),(3,4),(-7,6),(-7,14),(-13,11)],C)
  poly([(-16,-5),(8,-5),(4,0),(-9,2)],gold,C)
  ln(-10,4,-10,11,wh,1.4);ln(-6,-12,-9,-18,C,2.5)
  poly([(-9,-18),(3,-21),(14,-16),(17,-9),(6,-14),(-8,-14)],gold,C)
 if id==7:
  ln(0,13,0,-14,C,2.7);ln(-14,-2,14,-2,C,2.7)
  for xx in [-14,14]:
   ln(xx,-2,xx,-9,C,2.7);circ(xx,-10,4.5,wh,C,2.6)
  circ(0,-14,4,wh,C,2.5);gem(0,12,7,gold,C)
 if id==10:
  for d in [-1,1]:
   ln(-d*15,-d*7,d*13,-d*7,C,4);ln(d*8,-d*14,d*16,-d*7,C,4);ln(d*8,0,d*16,-d*7,C,4)
 if id==24:
  ico(0,5,'book',C,1.55);poly([(0,-21),(3,-14),(10,-11),(3,-8),(0,0),(-3,-8),(-10,-11),(-3,-14)],gold,C,1)
 if id==13:ico(0,2,'cup',C,1.35);gem(0,-16,4,gold,C)
 c.restoreState()
def playcity(visit=True,building=False,training=False,progress=.5,count=None,pulse=0):
 landscape();top(back=True,gold_now=71 if building else 128 if training else 162)
 cap(139,99,191,'브랜포드   ·   IV')
 poly([(472,355),(526,355),(642,563),(352,563)],sand)
 box(154,359,692,104,wh,ink,8,1.7)
 unit(206,411,'');txt(253,399,'왕실 기사',19,ink,'l','b');txt(254,429,'IV',16,slate,'l','g')
 for X in (362,638):ln(X,377,X,445,soft,1.5)
 num=count if count!=None else 48 if building or training else 46
 txt(500,377,'주둔군',15,slate,'m','b')
 n=48+4*pulse
 wid=fm.stringWidth(str(num),'b',n); wunit=fm.stringWidth('명','b',23)
 start=500-(wid+7+wunit)/2
 txt(start,412,str(num),n,teal if pulse<.4 else '#108E74','l','b')
 txt(start+wid+7,421,'명',23,teal,'l','b')
 if building:
  box(362,297,276,50,ink,None,6);txt(385,321,'대수로',17,wh,'l','b');txt(614,321,'건설 중   15초',16,sand,'r','b')
  box(675,388,134,46,soft,None,5);txt(742,411,'모집',17,slate,'m','b')
  for dx in [408,414]:box(dx,443,3,10,gray)
  box(426,445,166,6,soft,None,3)
 else:b(675,388,134,'추가 모집' if training else '모집',True,46)
 if training and not building:
  box(406,445,188,6,soft,None,3)
  v=max(0,min(1,progress))
  if v>0:
   box(406,445,188*v,6,teal,None,min(3,94*v))
  gem(406+188*v,448,5,gold,teal)
 w=540 if visit else 249
 box(500-w/2,472,w,80,ink,None,39)
 for X,(id,label) in action_pos(visit):city_icon(X,512,id)
 if visit:
  ln(500,481,500,543,gray,1.3);hero(500,512,20)
def link_city(x,y,scale,visit,building=False,training=False):
 for X,(id,label) in action_pos(visit):
  link('s'+str(id),x+scale*(X-32),y+scale*480,64*scale,64*scale)
 link('s6',x+scale*150,y+scale*375,203*scale,80*scale)
 if not building:link('s28' if training else 's25',x+scale*675,y+scale*388,134*scale,46*scale)
 else:link('s7',x+scale*362,y+scale*297,276*scale,50*scale)
 link('s4',x+scale*812,y+scale*15,120*scale,39*scale)
def city_dialog(title,x,y,w,h):
 landscape();top(back=True);dialog(title,x,y,w,h)
def recruit():
 city_dialog('브랜포드   /   모집',121,78,758,422)
 unit(201,221,'');txt(258,204,'왕실 기사',22,ink,'l','b');txt(258,241,'인구 1   ·   6 G   ·   5초',16,slate,'l','b')
 b(488,188,44,'',False,44);ln(502,210,518,210,teal,2);b(738,188,44,'',False,44);ln(752,210,768,210,teal,2);ln(760,202,760,218,teal,2)
 txt(635,206,'6명',29,teal,'m','b');txt(635,250,'추가 모집 가능   20명',16,slate,'m','b')
 bar(166,286,661,.30,teal,soft,6);circ(364,289,10,wh,teal,3)
 for j,(name,before,after) in enumerate([('인구','120명','114명'),('골드','162 G','126 G'),('완료 후 주둔군','46명','52명')]):
  X=264+233*j
  if j:ln(X-117,321,X-117,391,soft)
  txt(X,330,name,16,slate,'m','b');txt(X-20,370,before,19,ink,'r','b');arrow(X-12,370,X+13,370,gray)
  txt(X+24,370,after,19,teal if j==2 else red,'l','b')
 txt(166,451,'훈련  30초',19,slate,'l','b');b(465,425,362,'6명 모집      36 G',True,51)
def extra_recruit():
 landscape();top(back=True,gold_now=128);dialog('브랜포드   /   추가 모집',121,78,758,422)
 unit(199,217,'');txt(255,202,'왕실 기사',21,ink,'l','b');txt(255,237,'인구 1   ·   6 G   ·   5초',16,slate,'l','b')
 txt(810,196,'추가 모집 가능',17,slate,'r','b');txt(810,233,'15명',27,teal,'r','b')
 ln(165,268,834,268,soft)
 txt(169,300,'현재 주문',16,slate,'l','b');txt(293,300,'2 / 6명',18,ink,'l','b')
 bar(411,297,214,2.5/6,teal,soft,6);txt(826,300,'4명 남음',17,slate,'r','b')
 box(159,335,678,62,bg,None,5);txt(177,366,'추가 인원',17,slate,'l','b')
 b(387,347,40,'',False,38);ln(400,366,414,366,teal,2)
 txt(500,365,'3명',24,ink,'m','b');b(574,347,40,'+',False,38)
 txt(815,365,'+15초',18,slate,'r','b')
 txt(167,450,'인구   115명  →  112명',18,ink,'l','b')
 b(465,425,362,'3명 추가      18 G',True,51)
def tech():
 box(0,0,1000,563,bg);top(back='도시로',gold_now=128)
 txt(37,100,'브랜포드',25,ink,'l','b');txt(171,100,'건물 계통도',18,teal,'l','b')
 for j,(k,t) in enumerate(zip(['book','sun','scroll','gem'],['마법','신앙','주술','고대'])):
  x=531+j*111;box(x,80,98,40,mint if j==1 else wh,teal if j==1 else soft,5);ico(x+21,100,k);txt(x+60,100,t,16,teal if j==1 else slate,'m','b')
 xs=[96,295,495,695,897]
 for j,x in enumerate(xs):
  if j==3:box(x-93,137,186,254,'#E1EBE1',None,6)
  txt(x,157,['I','II','III','IV','V'][j],19,teal if j<4 else slate,'m','g')
  if j==3:gem(x+38,157,6,gold)
  txt(x,365,['민병대','경비병','근위대','왕실 기사','태양 성기사'][j],16,teal if j==3 else slate,'m','b')
 for j in range(1,5):
  X=xs[j-1]+72;Y=xs[j]-72;M=(X+Y)/2;C=teal if j<4 else gray
  for y in ([260] if j==1 else [211,309]):ln(X,y,M,y,C,2)
  ln(M,211,M,309,C,2)
  for y in [211,309]:arrow(M,y,Y-2,y,C)
  gem(M,260,5,wh,C)
 for j,names in enumerate([['마을 회관'],['농장','훈련소'],['시장','성당'],['상단 회관','기사단 본부'],['대수로','태양 대성당']]):
  for k,name in enumerate(names):
   x=xs[j];y=260 if j==0 else 211+k*98
   box(x-72,y-30,144,60,teal if j<4 else sand if not k else wh,teal if j<4 else gold if not k else gray,6,2)
   if j<4:
    ln(x-57,y,x-52,y+5,mint,2.5);ln(x-52,y+5,x-44,y-6,mint,2.5)
   elif k:ico(x-51,y,'cup',slate,.9)
   else:gem(x-52,y,7,gold)
   txt(x+11,y,name,16,wh if j<4 else ink,'m','b',108)
 box(25,406,950,136,ink,None,7)
 txt(54,446,'대수로',23,wh,'l','b');txt(54,499,'인구 증가량    +6 → +12명 / 분',17,mint,'l','b')
 ico(398,446,'coin',wh);txt(424,446,'60 G',19,wh,'l','b')
 txt(531,446,'30초',19,wh,'l','b')
 txt(387,499,'왕실 기사 4명    훈련 30초 정지',16,sand,'l','b')
 b(724,445,219,'건설 시작',False,56)
def status():
 city_dialog('브랜포드   /   도시 상태',136,125,728,309)
 castle(256,356,1.13);ln(374,223,374,397,soft,1.5)
 for j,(t,n) in enumerate([('인구','120명'),('골드 생산량','+12 G'),('인구 증가량','+6명')]):
  y=241+j*64;txt(416,y,t,18,slate,'l','b');txt(744,y,n,24,teal if j else ink,'r','b')
  if j:txt(767,y,'/ 분',17,slate)
  if j<2:ln(416,y+32,815,y+32,soft)
def magic():
 city_dialog('브랜포드   /   마법 학습',74,83,852,407)
 hero(155,211,37);txt(212,201,'레온',23,ink,'l','b');txt(212,231,'Lv. 8',17,teal,'l','g')
 for j,(k,s,st) in enumerate([('shield','수호의 빛','학습 가능'),('sun','여명','습득함'),('cup','태양의 축복','전설 단계')]):
  y=293+j*63;box(115,y-27,366,54,mint if not j else bg,teal if not j else soft,5)
  ico(149,y,k,ink,1.25);txt(183,y,s,18,ink,'l','b');txt(458,y,st,15,teal if not j else slate,'r','b')
 ln(510,179,510,456,soft,1.5)
 gem(703,229,47,sand);ico(703,229,'shield',ink,2.2)
 txt(703,306,'수호의 빛',24,ink,'m','b');txt(703,353,'아군 한 부대의 피해를 5초간 30% 줄인다.',16,slate,'m')
 b(560,401,286,'배우기     30 G')
def army(x,y,counts,enemy=False):
 for j,v in enumerate(counts):
  X=x+81*j
  if v:unit(X,y,'',v,enemy,j==2)
  else:box(X-29,y-36,58,72,None,soft,4)
def fight():
 box(0,0,1000,563,'#D4DBCA')
 poly([(0,0),(151,0),(177,132),(146,258),(159,356),(110,460),(0,460)],'#B3C8AC')
 poly([(98,232),(242,242),(461,283),(758,248),(1000,203),(1000,287),(759,300),(460,343),(234,294),(98,300)],'#E4DABE')
 castle(103,282,1.49)
 box(31,304,148,37,wh,teal,5);target(54,322,9);txt(118,322,'브랜포드',17,teal,'m','b')
 for x,y in [(951,130),(885,221),(936,358)]:
  ln(x,y-54,x,y+16,slate,3);poly([(x,y-54),(x-51,y-54),(x-37,y-36),(x-51,y-20),(x,y-20)],red,ink)
  ico(x-21,y-37,'blade',wh,.8)
 for x,y in [(215,95),(120,46),(299,401),(787,108),(831,381),(893,395),(49,413)]:
  for dx,dy in [(0,0),(-18,13),(16,8)]:
   poly([(x+dx,y+dy-20),(x+dx-11,y+dy+8),(x+dx+11,y+dy+8)],'#86A991',gray)
 for i,(x,y) in enumerate([(260,190),(438,240),(368,356),(461,394),(557,210),(601,281),(706,322),(550,391)]):
  enemy=i>=4;C=red if enemy else teal
  circ(x,y,21,None,C,2)
  soldier(x,y,1.46,enemy,i in (2,6));cap(x,y+16,35,[8,7,3,2,4,8,4,3][i],C);bar(x-22,y-83,44,.81-i*.048,C)
 arrow(678,266,481,231,red,True)
 box(213,11,574,69,wh,ink,6,1.5);target(250,40)
 txt(281,39,'브랜포드 방어전',20,ink,'l','b');txt(520,39,'20',19,teal,'m','g');txt(569,39,'VS',16,slate,'m','g');txt(615,39,'19',19,red,'m','g')
 txt(748,39,'00:08',20,ink,'r','g');bar(237,63,526,20/39,teal,red,7)
 box(0,446,1000,117,ink);hero(75,505,40)
 army(183,504,[8,7,3,2,0,0,0,0])
 for j in range(2):gem(858+72*j,506,31,sand if not j else gray);ico(858+72*j,506,['sun','blade'][j],ink,1.35)
def plan():
 box(0,0,1000,563,bg);top(back=True)
 box(43,84,914,110,wh,slate,6)
 castle(116,175,.67);target(195,139)
 txt(231,138,'브랜포드 방어전',25,ink,'l','b')
 txt(591,122,'아군  25',20,teal,'l','b');txt(911,122,'적군  25',20,red,'r','b')
 bar(592,157,318,.5,teal,red,8)
 for x,s in [(151,'도시'),(363,'주둔군'),(609,'참전'),(865,'잔류')]:txt(x,229,s,17,slate,'m','b')
 for i,(name,n,a) in enumerate([('브랜포드',46,19),('돌마루',32,6)]):
  Y=285+i*78
  box(43,Y-34,914,68,mint if not i else wh,None,5)
  castle(99,Y+22,.42)
  txt(151,Y,name,19,ink,'l','b')
  if not i:target(252,Y,9)
  txt(363,Y,n,21,slate,'m','g')
  for sign in [-1,1]:b(609+sign*89-19,Y-18,38,'+' if sign>0 else '-',False,36)
  txt(609,Y,a,24,teal,'m','g')
  txt(865,Y,n-a,22,ink,'m','g')
  bar(562,Y+23,94,a/n,teal,soft,4)
 ln(44,425,955,425,soft)
 txt(65,482,'지휘관',18,slate,'l','b')
 hero(207,482,28,False,True);hero(288,482,28,True);txt(354,482,'레온',19,ink,'l','b');b(480,461,158,'지휘 배정',False,44)
 b(708,453,247,'방어전 시작',True,57)
def draw(i):
 if i==1:field(start=True)
 if i==2:
  field(True)
  box(238,431,746,117,wh,ink,6)
  hero(294,488,36,False,True);txt(358,467,'레온',19,ink,'l','b');txt(358,511,'12 / 30',16,teal,'l','b')
  for j in range(8):
   X=477+63*j
   if j==3:unit(X,487,'',12)
   else:box(X-26,452,52,72,bg,soft,4);txt(X,488,j+1,16,gray,'m','g')
 if i==3:field(True,True);cap(630,170,133,'별빛 성소')
 if i==4:
  field()
  box(430,439,547,108,wh,ink,6);castle(485,522,.60)
  txt(552,474,'브랜포드',22,ink,'l','b')
  for k in range(5):gem(560+17*k,513,5,gold if k!=4 else soft)
  unit(725,491,'',46);txt(798,506,'대기 중',14,slate,'m','b');txt(798,474,'왕실 기사',15,ink,'m','b');b(851,472,109,'입장')
 if i==5:playcity()
 if i==6:
  city_dialog('왕실 기사   /   IV',181,133,638,291)
  soldier(287,375,2.6);ln(384,229,384,396,soft)
  for j,(t,v) in enumerate([('공격력','11'),('체력','88'),('사거리','96')]):
   Y=249+j*56;txt(436,Y,t,18,slate,'l','b');txt(750,Y,v,24,ink,'r','g')
   if j<2:ln(436,Y+28,751,Y+28,soft)
 if i==7:tech()
 if i==23:status()
 if i==24:magic()
 if i==-1:playcity(True,False,True,progress=0)
 if i==0:playcity(False)
 if i==25:recruit()
 if i==26:playcity(True,True)
 if i==27:playcity(True,False,True,progress=.5)
 if i==28:extra_recruit()
 if i==8:
  field(overlay=True);dialog('공유 금고')
  for j,(k,t,N) in enumerate(zip(['coin','book','sun','scroll','gem'],['골드','연구','기적','부적','유물'],[162,2,1,0,3])):
   X=272+j*114;ico(X,215,k,ink,1.5);txt(X,253,t,17,slate,'m','b');txt(X,295,N,24,ink,'m','g')
  ln(219,332,780,332,soft);txt(246,368,'세수',17,slate);txt(746,368,'+14 G  /  분',18,teal,'r','b')
  txt(246,411,'브랜포드',17,slate);txt(746,411,'+12 G  /  분',18,teal,'r','b')
 if i==9:
  field(overlay=True);dialog('레온',151,80,698,406);hero(272,239,57,False,True);txt(272,329,'Lv. 8',21,ink,'m','g');bar(204,363,136,.61)
  for j,t in enumerate(['장비','성물','마법']):
   Y=202+88*j;txt(399,Y,t,18,slate,'l','b')
   for k in range([4,1,3][j]):
    X=510+k*76;box(X-29,Y-29,58,58,bg,soft,4)
    if k<2:ico(X,Y,[['blade','shield'],['cup'],['sun','book']][j][k],ink,1.6)
 if i in (10,30):
  fieldBase();top(back='도시 열기')
  dialog('병력 교체',101,76,798,441)
  box(126,155,748,147,bg,soft,4)
  castle(202,245,.66);txt(202,275,'브랜포드',18,ink,'m','b')
  for j,(name,n) in enumerate([('주둔군',46),('원군 예약',19),('받을 수 있는 병력',27)]):
   txt(300,188+j*40,name,16,slate)
   txt(539,188+j*40,str(n)+'명',21,teal if j==2 else ink,'r','b')
  unit(711,211,'왕실 기사',46)
  hero(169,352,26);txt(213,350,'레온',21,ink,'l','b');txt(312,350,'지도력   0 / 30',17,teal,'l','b')
  for j in range(8):
   X=185+90*j;active=i!=29 and j==3
   box(X-38,406,76,86,mint if active else bg,teal if active else soft,5)
   txt(X,449,'+' if active else j+1,22,teal if active else gray,'m','b')
  if i==10:arrow(681,241,457,429,teal,True)
  if i==30:
   c.saveState();c.setFillColor(color(ink));c.setFillAlpha(.56);c.rect(0,-563,1000,563,fill=1,stroke=0);c.restoreState()
   box(203,135,594,304,wh,ink,7,2)
   unit(272,202,'');txt(333,187,'왕실 기사',22,ink,'l','b')
   txt(333,226,'브랜포드   →   레온 4번 칸',17,slate)
   txt(749,205,'12 / 27명',26,teal,'r','b')
   b(235,270,44,'',False);ln(248,290,266,290,teal,2);b(721,270,44,'+',False)
   bar(298,286,404,12/27,teal,soft,8);circ(298+404*12/27,290,11,gold,ink)
   txt(500,333,'44%',17,teal,'m','b')
   b(235,364,163,'취소',False,48);b(412,364,353,'12명 배정',True,48)
 if i==29:
  field(True)
  box(307,122,226,53,wh,teal,6,2)
  txt(326,148,'왕실 기사',17,ink,'l','b');txt(513,148,'최대 27명',18,teal,'r','b')
  poly([(410,175),(430,175),(420,185)],teal)
  arrow(502,314,460,283,teal,True)
 if i==31:
  fieldBase();top(back='필드로')
  dialog('공성 준비',52,78,896,412)
  hero(152,228,54,False,True);txt(236,209,'레온',25,ink,'l','b');txt(236,252,'직속 부대  27명',18,teal,'l','b')
  castle(667,269,.91,True);txt(757,209,'달샘',25,ink,'l','b');txt(757,252,'수비대  14명',18,red,'l','b')
  txt(500,272,'VS',31,ink,'m','g')
  for j in range(8):
   X=105+46*j
   box(X-20,308,40,63,wh if j in (0,3) else bg,teal if j in (0,3) else soft,4)
   if j in (0,3):
    soldier(X,350,.73);txt(X,361,15 if j==0 else 12,14,teal,'m','g')
   else:txt(X,340,j+1,14,gray,'m','g')
  unit(669,338,'',14,True,True);txt(725,338,'달빛 술사',17,ink,'l','b')
  ln(79,391,921,391,soft);b(348,412,304,'공성 출발     3초',True,53)
 if i==32:
  fieldBase();castle(867,337,1.7,True);cap(868,374,114,'달샘',red)
  box(192,20,616,71,wh,ink,6)
  txt(231,53,'달샘 공성전',23,ink,'l','b')
  for X,name,col in [(512,'27명',teal),(583,'VS',gray),(652,'14명',red)]:txt(X,53,name,18,col,'m','b')
  bar(224,76,554,27/41,teal,red,6)
  for x,y,n,hostile in [(395,271,15,False),(450,361,12,False),(604,302,14,True)]:
   C=red if hostile else teal
   circ(x,y,30,None,C,2);soldier(x,y,1.83,hostile,hostile);cap(x,y+25,47,n,C)
  arrow(577,275,438,249,red,True)
  box(0,443,1000,120,ink);hero(80,503,39);army(188,503,[15,0,0,12,0,0,0,0])
  gem(895,503,31,sand);ico(895,503,'sun',ink,1.45)
 if i==33:
  fieldBase();top(back='필드로');dialog('공성 결과',192,82,616,400)
  castle(500,269,.92);txt(500,309,'달샘 점령',28,teal,'m','b')
  txt(500,365,'레온    ·    생존  24명      전사  3명      적 처치  14명',19,ink,'m','b')
  b(375,407,250,'세계 지도로',True,49)
 if i==34:
  field()
  gem(658,306,32,wh,teal);ico(658,306,'blade',ink,1.4)
  cap(658,247,109,'제재소',teal)
  box(408,434,573,114,wh,teal,6)
  txt(443,468,'제재소',21,ink,'l','b');txt(443,514,'건설 비용 20% 감소',17,slate)
  txt(927,489,'확보 완료',20,teal,'r','b')
 if i==11:
  field(True,True,overlay=True);dialog('늑대 소굴')
  hero(328,258,58);txt(328,351,'레온   12명',21,ink,'m','b');txt(500,265,'VS',32,slate,'m','g')
  poly([(620,212),(648,229),(697,229),(725,212),(706,292),(672,322),(639,292)],rose,red,3)
  for x in (655,688):gem(x,263,5,red,red)
  txt(674,351,'늑대 무리   9명',20,red,'m','b');b(264,392,222,'돌아가기',False);b(513,392,222,'교전')
 if i==12:
  field(overlay=True);dialog('전리품',261,103,478,353)
  hero(361,247,49);txt(361,326,'Lv. 8    →    9',18,teal,'m','b')
  arrow(438,243,505,243);gem(598,245,54,sand);ico(598,245,'scroll',ink,2);txt(598,326,'부적  +1',20,ink,'m','b')
  b(347,378,306,'영웅 확인')
 if i==13:
  city_dialog('성물 봉헌',186,104,628,357)
  hero(310,253,49);ico(500,245,'cup',ink,2.1);castle(681,296,.81)
  arrow(391,253,446,253);arrow(550,253,605,253)
  for x,s in [(310,'레온'),(500,'태양의 성배'),(681,'브랜포드')]:txt(x,333,s,18,ink,'m','b')
  b(321,386,356,'봉헌')
 if i==14:
  field(False,False,True)
  box(443,434,530,112,wh,red,6);castle(500,520,.60,True);txt(565,475,'달샘',25,red,'l','b');txt(566,511,'달빛 술사',16,slate,'l','b');unit(728,491,'',14,True,True);txt(879,491,'수비대 14명',17,red,'m','b')
 if i==15:
  field(False,False,True,overlay=True);dialog('원정',114,79,772,411)
  castle(257,258,.74);castle(742,258,.74,True)
  txt(257,289,'돌마루',21,teal,'m','b');txt(742,289,'달샘',21,red,'m','b')
  arrow(371,216,619,216,slate,True);txt(500,186,'12초',17,slate,'m','b');txt(500,323,'VS',26,gray,'m','g')
  b(172,323,38,'-',False);b(309,323,38,'+',False);txt(259,341,'19',25,teal,'m','g');txt(740,341,'16',25,red,'m','g')
  txt(256,394,'잔류  4',16,slate,'m');txt(742,394,'도착 시 예상',16,slate,'m');b(378,417,244,'출발')
 if i==16:
  field(False,False,True,True)
  for j in range(12):ln(304+j*40,334,330+j*40,334,teal,3)
  cap(834,335,150,'달샘 해방',teal)
  box(507,448,452,90,wh,teal,5);unit(565,492,'',8,False,True);txt(640,493,'달빛 술사',23,teal,'l','b');b(795,474,145,'전선 편성')
 if i==17:plan()
 if i==18:fight()
 if i==19:
  landscape();dialog('4차 웨이브',186,74,628,414)
  castle(500,277,.98);target(369,321);txt(522,321,'브랜포드 수비 성공',26,teal,'m','b')
  ln(247,356,751,356,soft)
  txt(392,389,'전사   5명',19,red,'m','b');txt(604,389,'귀환   20명',19,ink,'m','b')
  b(373,425,254,'다음 라운드')
 if i==20:
  landscape();box(267,103,466,358,wh,ink,6);ico(500,169,'cup',ink,2.5)
  txt(500,247,'세계 통일',37,ink,'m','b');txt(500,307,'점령  7 / 7       최후 방어 성공',18,teal,'m','b')
  b(308,374,177,'타이틀',False);b(513,374,177,'새 게임')
 if i==21:
  landscape();txt(500,34,'ENTIRE WORLD',44,ink,'m','g')
  b(361,391,278,'새 게임');b(361,444,278,'설정',False);b(361,497,278,'종료',False)
 if i==22:
  field(overlay=True);dialog('설정',218,90,564,394)
  for j,(t,s) in enumerate([('음량',.7),('화면 크기',.5),('마우스 감도',.35)]):
   y=204+56*j;txt(264,y,t,18,ink,'l','b');bar(436,y-3,268,s);circ(436+268*s,y,9,wh,teal,2)
  b(258,402,211,'게임 종료',False);b(530,402,211,'돌아가기')


raw="""세계 필드|기본 화면|다음에 어디로 갈지 지형과 안개를 보고 고른다.|상단|왼쪽에는 자원, 오른쪽에는 편성과 메뉴를 둔다. 목표 성과 다음 웨이브까지 남은 시간은 탐험 화면 오른쪽 위에서만 보인다.|필드|본성 한 곳과 영웅 한 명으로 시작한다. 공격받을 성과 미니맵의 같은 지점에 붉은 조준 표식을 붙인다.|하단|왼쪽에 미니맵, 그 옆에 보유 영웅만 둔다. 아무것도 선택하지 않으면 나머지는 비워 둔다.|초상화 또는 영웅 선택|02,04,08,17,22
영웅 선택과 이동|필드 상태|왼쪽 클릭으로 영웅을 선택하고 오른쪽 클릭으로 대상을 정한다.|선택|초상화와 발밑에 선택 표시가 생긴다. 하단에는 현재 부대 여덟 칸을 그린다.|이동과 방문|땅을 우클릭하면 이동한다. 아군 성을 우클릭하면 어느 쪽에서든 성 둘레에 도착한 뒤 병력 교체가 열린다.|공격|발견한 적 성을 우클릭하면 선택한 영웅과 성 한 쌍의 공성 준비가 열린다. 출발 전까지 인원은 변하지 않는다.|좌클릭 선택   ·   우클릭 대상|29,10,31,34,03
거점 발견|필드 상태|안개 너머에 무엇이 있었는지 영웅의 이동으로 알아낸다.|발견 전|미탐험 지형은 안개로 덮는다. 거점의 이름, 좌표, 보상, 클릭 영역도 만들지 않는다.|발견 후|대상이 보이면 작은 표식을 둔다. 커서를 올린 대상 한 곳에만 이름을 붙인다.|도착 후|시설은 확보 상태로 바뀐다. 몬스터는 교전으로, 성물은 획득 연출로 연결한다.|발견한 대상에 직접 접근|02,11,12
아군 도시 선택|필드 상태|어떤 유닛이 몇 명 대기 중인지 필드에서 바로 확인한다.|필드|선택된 성의 외곽만 강조한다. 평소에는 모든 도시에 이름과 병력 수를 띄우지 않는다.|하단 중앙|도시 전경과 단계, 생산 유닛 전신과 대기 인원을 왼쪽부터 읽는다.|오른쪽 끝|입장으로 도시 전경을 연다. 영웅의 위치와 무관하게 가능하다. 방문자의 자리는 만들지 않는다.|도시 재선택 또는 입장|05,06,01
도시 전경|전체 화면|이 성에 훈련을 마친 주둔군이 몇 명인지 먼저 확인한다.|도시 안으로|성의 성장 단계에 맞는 전경과 음악으로 전환한다. 하단 중앙에 원형 아이콘을 한 줄로 모은다.|주둔군이 중심|현재 성에 있는 46명을 가장 크게 표시한다. 훈련 중인 인원은 제외한다. 추가 모집 가능 인원과 비용은 모집 창에서만 보여준다.|방문 중에만|초상 오른쪽은 병력 교체과 마법 학습이다. 봉헌은 조건이 맞을 때만 보인다. 모집과 건설에는 방문이 필요 없다.|모집을 눌러 수량과 비용 확인|25,23,07,06,10
유닛 상세|상세 창|선택한 유닛의 현재 능력치를 확인한다.|진입|도시 하단의 투구 아이콘을 누른다. 유닛 그림을 선택해도 같은 창이 열린다.|선택한 유닛|전신과 단계, 공격력, 체력, 사거리만 읽는다. 같은 도시 출신이라도 실제 선택한 단계의 값을 쓴다.|닫기|직전 대상과 위치로 돌아간다. 다른 사상에서 무엇이 되는지는 도시의 테크트리에서 비교한다.|닫으면 원래 화면으로 복귀|05,09,10,14
도시 테크트리|도시 하위 페이지|어떤 건물을 먼저 지어야 이 성의 다음 티어가 열릴까?|열과 연결선|열마다 해당 티어에 필요한 건물을 놓는다. 두 선이 합쳐지면 양쪽 모두 필요하다. 체크는 완공, 금색은 선택한 건물이다.|사상별 경로|세 번째 티어부터 사상에 따라 필요한 건물과 모집 유닛이 달라진다. 현재 신앙 경로를 보고 있다. 다른 사상은 미리보기다.|공사 결정|대수로 건설에 60 G와 30초가 든다. 훈련 중인 4명도 그만큼 늦어진다. 필수 건물과 조건을 모두 갖춰야 다음 티어가 열린다.|공사 중에도 다른 성은 계속 훈련 가능|26,27,13,05,08
공유 금고|상세 창|지금 가진 자원과 실제로 적용 중인 효과를 확인한다.|진입|자원 띠를 누른 경우에만 자원 이름과 상세 수입을 펼친다.|가운데|골드와 네 사상 자원을 같은 순서로 배치한다. 성배는 영웅 개인 소지품이다.|아래쪽|확보한 시설의 효과만 표시한다. 미발견 제재소나 채석장의 존재를 미리 알려주지 않는다.|닫으면 직전 화면으로 복귀|01,05
영웅 상세와 장비|상세 창|이 영웅을 어디에 투입할지 능력과 소지품으로 판단한다.|왼쪽|선택한 영웅 한 명의 초상, 레벨, 경험치 진행도를 놓는다.|오른쪽|장비, 실물 성물, 습득한 마법을 슬롯으로 구별한다. 비어 있는 슬롯은 실제 수용량에만 쓴다.|상호작용|아이템을 선택해야 효과가 열린다. 도시 방문과 전선 지휘는 각각 해당 상황에서만 조작한다.|초상화에서 열고 선택한 영웅으로 복귀|02,06,24,10,13
방문 영웅과 주둔군|두 대상의 창|성에 도착하면 주둔군 사진을 영웅의 여덟 칸 중 원하는 곳으로 옮긴다.|두 대상|영웅이 성에 도착하면 병력 교체 창이 열린다. 위쪽은 클릭한 성, 아래쪽은 선택한 영웅이다.|끌어 놓기|유닛 사진을 끌면 받을 수 있는 칸이 밝아진다. 빈칸에는 새 부대를 만들고 같은 출신과 등급끼리는 합친다.|인원 결정|놓은 뒤 비율 바로 인원을 고른다. 영웅의 부대를 출신 도시로 끌어 돌려보낼 수도 있다.|사진 또는 4번 칸을 누르면 수량 선택|30,02,29,05
중립 몬스터 조우|두 대상의 창|지금 교전할지 돌아갈지 결정한다.|진입|직접 만난 몬스터가 있을 때만 열린다. 모든 중립 거점을 전투로 만들지는 않는다.|좌우|현재 영웅과 상대 한 무리만 보여준다. 조우한 대상의 전력은 양쪽에 같은 단위로 쓴다.|결정|이탈과 교전을 양쪽에 둔다. 탐험 전투는 짧은 자동 판정을 우선 제안하며 소요 시간은 미정이다.|교전 후 같은 위치로 복귀|12,02
전리품과 성장|일시 표시|전투나 탐험으로 달라진 점을 보고 바로 다음 행동을 한다.|발생 위치|획득한 아이콘이 영웅에서 보관 위치로 이동한다. 자원은 상단, 경험치는 해당 초상화로 간다.|변화|레벨 상승과 새 아이템만 잠깐 강조한다. 그림은 획득한 보상을 펼쳐 본 경우다.|종료|단순 획득은 자동으로 사라진다. 교체가 필요할 때만 장비 상세로 이어진다.|결과를 닫느라 이동이 끊기지 않음|09,02
성물 봉헌|두 대상의 창|전설 건물의 조건을 채우기 위해 성물을 봉헌할지 결정한다.|진입 조건|알맞은 성물을 가진 영웅이 방문하면 하단에 성배 아이콘이 생긴다. 테크트리의 마지막 칸에서도 같은 창을 연다.|가운데|영웅, 성물, 성 순서로 한 줄에 놓는다. 다른 장수나 성물 목록은 끼워 넣지 않는다.|결과|봉헌하면 성물이 소모되고 태양 대성당 건설 조건 하나가 충족된다. 나머지 건물과 자원, 건설 시간도 필요하다.|봉헌 후 건물 조건을 갱신|05,07,09
적 도시 정찰|필드 상태|적 성을 좌클릭하면 알려진 수비대만 살핀다.|발견 전|안개 속 성은 목표로 지정할 수 없다. 클릭 영역도 없다.|발견 후|성의 모습과 수비 유닛이 하단에 보인다. 다른 객체의 명령은 여기에 두지 않는다.|두 공격 경로|영웅을 선택한 뒤 이 성을 우클릭하면 공성, 아군 성을 선택한 뒤 우클릭하면 원정으로 이어진다.|정찰은 선택만 바꾼다|31,15,02,04
원정 편성|두 대상의 창|수비에 남길 병력과 공성에 쓸 병력을 함께 판단한다.|왼쪽|도달 가능한 아군 출발지와 가용 병력만 표시한다. 출발지가 여러 곳이면 그 자리에서 고른다.|가운데|이동 경로, 소요 시간과 출정 인원을 배치한다. 수량을 바꾸면 출발지 잔류 병력이 즉시 바뀐다.|오른쪽|정찰한 수비대와 도착 시 예상을 구분한다. 원군 예약을 줄여야 한다면 전선 편성에서 변경한다.|출발하면 이동 부대가 필드에 나타남|16,17,14
행군과 도시 손바뀜|필드 상태|방금 전까지 적이던 유닛이 내 병력이 되는 순간을 본다.|행군 중|출발지와 목표 사이의 도로에 부대가 실제로 전진한다. 해당 부대를 고르면 경로와 잔여 시간이 나온다.|점령 순간|깃발, 성문, 미니맵 표식이 함께 바뀐다. 같은 유닛의 진영색이 뒤집힌다. 그림은 해방 직후다.|점령 이후|새 주둔군이 도시와 편성에 나타난다. 실패하면 소유권은 그대로다. 함락 때는 반대 순서로 처리한다.|성공 보상은 실제로 열린 선택지로 보여줌|04,17
전선 편성|전체 화면|이번에 공격받는 성을 보고 각 도시에서 몇 명을 보낼지 정한다.|목표 성 하나|맨 위에 공격받을 성과 양군의 규모를 둔다. 붉은 표식은 필드와 같다. 예시에서는 브랜포드가 공격받는다.|도시별 참전 인원|보유 도시만 표시한다. 브랜포드 19명과 돌마루 6명이 합류한다. 참전 수만큼 잔류 수가 줄고, 원정 병력은 제외된다.|지휘관 한 자리|현재 지휘관을 눌러 한 명을 고른다. 다른 영웅은 선택 중에만 나타난다. 마감 전 도착할 수 없는 경우에만 시간을 보여준다.|마감 또는 조기 시작 시 한 전장으로 이동|01,18
목표 성 방어전|전체 화면|적의 공격을 받는 성 하나를 지키면서 마법을 쓸 순간을 고른다.|상단 중앙|조준 표식과 성 이름을 유지한다. 같은 줄에 양군의 남은 인원과 전투 경과 시간을 둔다. 전장 전환 조작은 없다.|하나의 전장|모든 원군이 같은 전장에 합류한다. 연속 지형에서 스택별로 이동하고 교전한다. 발밑은 남은 인원, 머리 위는 체력이다.|아래쪽|지휘관, 최대 8개 아군 스택, 사용할 수 있는 마법 순서다. 주문을 조준할 때도 시간이 흐른다.|경영을 멈추고 이 전투 한 번으로 판정|19
방어전 결과|결과 화면|이번 웨이브가 끝나고 목표 성이 누구의 땅이 됐는지 확인한다.|한 번의 판정|목표 성 한 곳의 전경과 깃발을 크게 보여준다. 전선이 무너지면 잔류군을 정산에 반영하는 안이다. 추가 전투는 열지 않는다.|병력 정산|전사와 귀환 인원을 표시한다. 이번 예시는 참전 25명 중 5명이 전사하고 20명이 귀환했다.|다음 라운드|함락됐다면 아군 편성에서 지운다. 도시의 사상과 발전 단계는 유지되므로 이후 적이 같은 유닛을 생산할 수 있다.|세계 통일과 최후 방어를 모두 달성하면 엔딩|01,20
최종 승리와 패배|결과 화면|이번 원정의 결말을 보고 다시 도전한다.|승리|모든 도시를 보유하고 최후 공세까지 막으면 통일된 세계를 배경으로 승리 결과를 띄운다.|패배|패배한 경우 마지막으로 무너진 지점과 원인을 같은 자리에 보여준다. 최종 패배 조건은 미정이다.|반복 플레이|새 판과 타이틀만 둔다. 다음 판에는 플레이어의 지식이 남는다.|한 판 종료|21,01
타이틀과 새 게임|시작 화면|한 번의 선택으로 새 지도를 열고 시작한다.|배경|멀리서 본 성과 세계의 풍경을 크게 쓴다. 제목은 상단 중앙에 둔다.|가운데 아래|새 게임이 첫 동작이다. 설정과 종료는 보조 동작이다. 저장이 없는 규칙이므로 불러오기는 없다.|시작|맵을 생성하는 동안 같은 배경을 유지하다 본성으로 전환한다. 월드 생성 옵션은 따로 요구하지 않는다.|첫 화면은 본성을 중심으로 한 3D 필드|01,22
설정과 종료|시스템 창|조작과 소리를 조정하고 안전하게 게임을 끝낸다.|진입|타이틀 또는 오른쪽 상단 메뉴에서 연다. 경영 중 시간 제한은 그대로 유지하는 안이다.|중앙|음량, 화면 크기, 카메라 감도 등 직접 조절할 항목만 배치한다. 조작키는 별도 펼침으로 둔다.|종료|진행 중인 판이 사라지는 동작은 한 번 더 확인한다. 닫으면 원래 선택과 카메라 위치로 돌아간다.|게임 도중 재시작은 확인 후 새 판으로 이동|01,21
도시 상태|도시 하위 창|브랜포드 한 곳의 인구와 현재 생산량을 확인한다.|성 아이콘|도시 하단의 성 아이콘으로 상태창을 연다. 영웅이 방문하지 않아도 세 지표를 모두 볼 수 있다.|세 가지 수치|현재 주민 수와 분당 골드 생산량, 인구 증가량이다. 주민을 모집하면 다음 주문의 인구 한도와 세수도 줄어든다.|공유 금고와 구분|상단 자원은 전체 보유량이다. 도시 상태창에는 이 도시의 기여분만 표시한다. 금고는 자원 아이콘으로 연다.|닫으면 같은 도시로 복귀|05,25,08
방문 영웅의 마법 학습|두 대상의 창|이 도시에서 지금 레온이 배울 수 있는 마법은 무엇인가?|방문자 한 명|브랜포드와 레온 한 쌍만 연결한다. 다른 영웅의 초상이나 장비는 없다. 도시를 떠나면 학습 창이 닫힌다.|왼쪽 목록|이 도시가 가르치는 주문 중 지금 배울 수 있는 것을 먼저 놓는다. 습득한 주문과 공개된 조건이 남은 주문은 구분한다.|오른쪽 미리보기|선택한 주문의 효과와 비용만 보여준다. 배운 마법은 영웅의 마법 목록에 들어가고 중복 결제는 막는다.|학습 후 목록 갱신, 닫으면 같은 도시로 복귀|05,09,18
모집 인원 지정|도시 하위 창|이 성의 인구와 공유 골드를 얼마나 써서 몇 명을 훈련할까?|수량과 상한|왕실 기사 1명에 주민 1명, 6 G, 5초가 든다. 주민 120명 중 100명을 남기면 20명, 골드로는 27명까지 가능해 상한은 20명이다.|주문 확정|6명 주문 시 주민 6명과 36 G를 한 번에 차감한다. 30초는 중단 없이 모두 훈련하는 시간이다. 주둔군은 아직 46명이다.|성별 대기열|이 주문은 브랜포드에만 추가된다. 골드는 모든 도시가 공유하므로 다른 성의 모집 가능 수가 달라질 수 있다.|주문 직전에 인구와 골드를 다시 확인|27,05,23
건설 중인 도시|도시 상태|건물을 짓는 동안 어떤 훈련이 멈췄고 언제 다시 시작되는지 본다.|모집 정지|기사 6명 중 2명이 나왔을 때 대수로 공사를 시작했다. 15초가 흘러도 대기 중인 병력은 48명이다. 남은 4명은 그대로다.|공사 진행|주둔군 수 아래의 진행 막대는 정지하고 일시 정지 기호가 붙는다. 위에는 건물과 남은 공사 시간을 표시한다. 인구와 골드는 계속 늘어난다.|자동 재개|완공하면 훈련이 멈춘 지점에서 재개된다. 비용은 다시 들지 않는다. 대수로의 인구 증가 효과는 완공 시점부터 적용된다.|건설 중에는 새 주문도 일시 제한하는 안|07,27,05
성별 생산 대기열|도시 상태|주둔군 수 아래에서 다음 한 명의 훈련이 얼마나 진행됐는지 읽는다.|현재 주둔군|6명 중 2명이 도착해 주둔군은 48명이다. 훈련 중인 4명은 아직 이 숫자에 포함하지 않는다.|다음 한 명|숫자 바로 아래의 금색 마름모가 왼쪽에서 오른쪽으로 움직인다. 한 명이 완성되면 48이 49로 바뀌며 짧게 강조된다.|주문이 끝나면|다음 훈련이 있으면 막대가 처음부터 다시 찬다. 마지막 한 명이 합류하면 막대만 사라진다. 숫자와 아이콘의 위치는 유지한다.|추가 모집에서 남은 주문과 모집 가능 인원 확인|28,07,26,05
추가 모집|도시 하위 창|현재 주문을 확인하고 이 성의 생산 대기열에 몇 명을 더 넣을지 정한다.|현재 한도|주민 115명에 보호 인구 100명, 공유 골드 128 G가 남았다. 현재 추가 모집 가능 인원은 15명이다.|현재 주문과 추가 주문|기존 주문 6명 중 2명이 합류했다. 새로 3명을 주문하면 남은 4명의 훈련이 끝난 뒤 15초 동안 3명이 차례로 합류한다.|확정 시점|창이 열려 있어도 훈련은 계속된다. 주민과 공유 골드가 변하면 한도를 갱신하고 확정 직전 다시 확인한다.|닫으면 같은 성의 주둔군 수로 복귀|27,05,25
영웅이 받을 수 있는 병력|필드 미리보기|영웅을 고른 뒤 아군 성 위에 포인터를 올려 받을 수 있는 병력을 살핀다.|이동 전|대상 위에 유닛과 최대 인원만 나타난다. 클릭하지 않아도 된다.|계산|주둔군 46명 중 19명은 원군 예약이다. 지도력이 충분하고 빈칸이 있으면 27명을 받을 수 있다.|우클릭|성을 우클릭하면 영웅이 현재 방향에서 접근한다. 도착한 시점의 병력과 남은 지도력으로 다시 계산한다.|미리보기는 병력을 예약하지 않는다|02,10,05
병력 수량 선택|두 대상의 창|왕실 기사를 레온의 4번 칸으로 끌어놓고 원하는 만큼 배정한다.|수량 조절|비율 바에서 27명 중 12명을 선택한 상태다. 더하기와 빼기 또는 휠로 한 명씩 조절한다.|확정|12명을 배정하면 성에는 34명이 남는다. 이 중 19명은 원군으로 예약돼 있다. 레온의 4번 칸에는 12명이 생긴다.|취소|취소하거나 창 밖에 놓으면 양쪽 병력은 변하지 않는다. 실제 이동은 확정할 때 한 번만 일어난다.|나머지 15명은 다른 칸에도 배정 가능|10,02
영웅의 공성 준비|두 대상의 창|레온을 좌클릭하고 달샘을 우클릭하면 두 부대가 마주 보인다.|공격군|왼쪽에는 선택한 영웅과 실제 직속 부대 여덟 칸만 표시한다. 다른 영웅과 아군 도시의 주둔군은 제외한다.|수비대|오른쪽에는 목표 성과 그곳에 남아 있는 유닛을 등급별로 나눈다. 이동 중 수비대가 변할 수 있다.|공성 출발|병력이 있으면 출발한다. 성 둘레에 이미 도착했다면 즉시 전투에 들어간다. 이동 중 다른 곳을 지정하면 취소한다.|도착 전까지 경영 시간 진행|32,02,14
영웅의 공성전|실시간 전투|성에 도착하면 영웅이 데려온 부대와 그 성의 수비대가 싸운다.|입장|성 둘레에 닿는 방향으로 진입한다. 빈 성은 수비대를 새로 만들지 않는다.|자동 전투|각 칸이 한 부대로 싸운다. 영웅의 마법을 한 번 사용할 수 있다. 병력이 쓰러지면 해당 칸의 수가 줄어든다.|시간|공성 중에는 필드 이동과 생산, 다음 웨이브의 시계가 정지한다. 전투는 실시간으로 진행된다.|적 수비대가 사라지면 점령|33,31
공성 결과|결과 화면|성이 누구에게 남았는지와 영웅의 생존 인원을 확인한다.|점령|수비대를 전멸시키고 아군이 생존하면 그 성은 아군 소유가 된다. 생존 부대는 영웅에게 남는다.|패배|성의 소유권은 유지된다. 전투에서 살아남은 수비대만 성에 남는다.|복귀|같은 라운드의 세계 지도로 돌아온다. 정상적으로 점령한 성에서는 징병과 영웅 방문 기능을 쓸 수 있다.|그대로 이어지는 경영 시간|02,05,10
시설 선택|필드 상태|시설 자체의 효과와 상태를 확인한다.|시설 좌클릭|제재소의 이름과 건설 비용 감소 효과, 확보 여부만 보여준다.|영웅이 선택됐을 때|아직 확보하지 않은 시설을 우클릭하면 선택한 영웅이 이동한다. 도착하면 효과가 적용된다.|확보한 뒤|효과는 유지되고 추가 파견은 없다. 시설은 영웅 목록이나 영웅별 명령을 만들지 않는다.|다른 시설에도 같은 규칙 적용|02,03,08"""
items=[r.split('|') for r in raw.splitlines()]
assert len(items)==34 and all(len(r)==11 for r in items)


def new(key,title):
 c.bookmarkPage(key);c.addOutlineEntry(title,key,level=0)
 c.saveState();c.translate(0,H);box(0,0,W,H,bg)
 c.setLineJoin(1);c.setLineCap(1)
def end():c.restoreState();c.showPage()
def link(key,x,y,w,h):c.linkRect('',key,(x,H-y-h,x+w,H-y),relative=0,thickness=0)
def head(ch,title,sub):
 txt(41,36,'ENTIRE WORLD',17,teal,'l','g')
 txt(215,36,'/    '+ch,15,gray,'l','b')
 txt(1338,36,'화면 설계 초안    ·    08',16,slate,'r','b')
 ln(42,62,1338,62,slate,1.2)
 txt(41,111,title,36,ink,'l','b')
 txt(42,164,sub,20,slate)
def wrap(x,y,s,w=267,n=17,step=26):
 l='';lines=[]
 for a in s.split():
  if fm.stringWidth((l+' '+a).strip(),'r',n)>w:lines.append(l);l=a
  else:l=(l+' '+a).strip()
 lines.append(l)
 for j,l in enumerate(lines):txt(x,y+j*step,l,n,slate)
 return len(lines)
def foot(number):
 ln(42,781,1338,781,soft)
 txt(42,813,'상호작용',16,teal,'l','b');link('pairs',36,790,102,44)
 txt(153,813,'전체 목록',16,teal,'l','b');link('home',146,790,106,44)
 txt(262,813,'공개 규칙',16,teal,'l','b');link('rules',254,790,104,44)
 txt(370,813,'도시 구조',16,teal,'l','b');link('city',363,790,97,44)
 txt(477,813,'웨이브',16,teal,'l','b');link('wave',470,790,89,44)
 txt(568,813,'도시 경영',16,teal,'l','b');link('economy',560,790,100,44)
 txt(665,813,'생산 순서',16,teal,'l','b');link('queues',655,790,95,44)
 txt(1338,813,'%02d  /  46'%(number+5),16,slate,'r','g')
def screen(i,x,y,scale=1):
 c.saveState();c.translate(x,-y);c.scale(scale,scale)
 q=c.beginPath();q.rect(0,-562.5,1000,562.5);c.clipPath(q,stroke=0)
 draw(i);c.restoreState();box(x,y,scale*1000,scale*562.5,None,slate,0,1.3)
def leftmouse(x,y,right=False):
 box(x-15,y-21,30,42,wh,ink,12,1.8)
 box(x+1 if right else x-13,y-18,12,16,gold if right else teal,None,4)
 ln(x,y-20,x,y-1,ink,1.1);ln(x-14,y,x+14,y,ink,1.1)
def mapfoot(no):
 ln(42,780,1338,780,soft)
 for j,(key,title) in enumerate([('pairs','01  필드'),('same','02  대상 비교'),('visit','03  접근과 전투'),('economap','04  도시와 부대'),('warmap','05  전선과 진행'),('home','전체 화면 목록')]):
  x=42+200*j
  if no==j+1:box(x-6,791,173,39,mint,None,6)
  txt(x+7,811,title,17,teal,'l','b');link(key,x-6,789,179,46)
 txt(1338,811,'%02d / 46'%no,16,slate,'r','g')
 end()
def gotoscene(i,x,y,w,h):link('s'+str(i),x,y,w,h)
matrix=[
 ('영웅','02',[('이동',2),None,('방문',10),('공성 준비',31),('확보',34),('교전',11),('지휘 배정',17)]),
 ('아군 성','04',[None,None,('도시 열기',5),('원정 준비',15),None,None,('원군 배정',17)]),
 ('적 성','14',[None]*7),
 ('시설','34',[None]*7),
 ('중립 몬스터','03',[None]*7),
 ('선택 없음','01',[None]*7)]
new('pairs','01   상호작용 지도')
head('INTERACTION MAP','무엇을 선택하고, 어디에 명령을 내리는가','왼쪽에서 선택한 객체를 찾고, 위에서 우클릭한 대상을 찾는다. 색이 있는 칸을 누르면 해당 화면으로 이동한다.')
leftmouse(65,227);txt(94,227,'좌클릭   선택',21,teal,'l','b')
leftmouse(305,227,True);txt(333,227,'우클릭   상호작용 대상',21,ink,'l','b')
for j,(name,fill) in enumerate([('즉시 이동',mint),('창에서 결정',sand),('전투 준비',rose)]):
 x=888+j*156;box(x,215,24,24,fill,soft,4);txt(x+34,227,name,16,slate,'l','b')
box(42,273,205,57,ink,None,5);txt(144,302,'선택한 객체',18,wh,'m','b')
for j,title in enumerate(['지면','아군 영웅','아군 성','적 성','시설·성물','중립 몬스터','방어 전선']):
 x=254+155*j;box(x,273,149,57,ink,None,5);txt(x+74,302,title,18,wh,'m','b')
for r,(name,idx,cells) in enumerate(matrix):
 y=337+59*r
 box(42,y,205,53,teal if r<2 else soft,None,5)
 txt(60,y+26,name,18,wh if r<2 else ink,'l','b');txt(226,y+26,idx,15,wh if r<2 else slate,'r','g');gotoscene(int(idx),42,y,205,53)
 for j,value in enumerate(cells):
  x=254+155*j
  if not value:
   box(x,y,149,53,wh,soft,4);ln(x+68,y+27,x+81,y+27,soft,1.8);continue
  title,idx=value
  fill=rose if j in (3,5) else mint if j in (0,4) or (r==0 and j==2) else sand
  box(x,y,149,53,fill,None,4)
  txt(x+12,y+26,title,17,ink,'l','b',104);txt(x+136,y+26,'%02d'%idx,14,slate,'r','g');gotoscene(idx,x,y,149,53)
txt(42,719,'가로선은 명령 없음.  적 성과 시설을 좌클릭하면 정보만 표시한다.  방문과 확보는 도착 시 완료된다.',17,slate)
txt(42,752,'아군 성끼리는 같은 성을 지정한 경우에만 연다.  전선은 편성 화면에서 지정한다.  안개 속 객체는 대상에서 제외한다.',16,slate)
mapfoot(1)
new('same','02   같은 대상, 다른 선택')
head('TARGET','같은 달샘을 눌러도 첫 선택이 결과를 바꾼다','선택한 대상은 청록색으로 유지한다. 오른쪽 클릭으로 목표를 지정해도 명령을 내리는 쪽은 바뀌지 않는다.')
for j,(title,src,idx,action,desc) in enumerate([
 ('성만 선택','달샘',14,'수비대 정찰','달샘이 생산하는 유닛과 현재 수비대를 본다. 병력은 움직이지 않는다.'),
 ('영웅에서 적 성으로','레온',31,'직속 부대로 공성','레온에게 배정한 부대만 출전한다. 출발을 확정하면 이동하고 도착 후 싸운다.'),
 ('아군 성에서 적 성으로','돌마루',15,'주둔군으로 원정','돌마루에 남은 병력에서 원정대를 정한다. 영웅 부대와 예약한 원군을 쓰지 않는다.')]):
 x=42+j*438
 txt(x,221,title,22,teal,'l','b');ln(x,248,x+418,248,slate)
 leftmouse(x+26,294);txt(x+55,294,src,21,ink,'l','b')
 if j:
  arrow(x+154,294,x+218,294);leftmouse(x+258,294,True);txt(x+286,294,'달샘',21,ink,'l','b')
 else:txt(x+202,294,'대상 지정 없음',17,gray)
 screen(idx,x,343,.418);gotoscene(idx,x,343,418,235)
 txt(x,615,'%02d'%idx,18,teal,'l','g');txt(x+42,615,action,21,ink,'l','b')
 wrap(x,662,desc,407,18,29)
mapfoot(2)
new('visit','03   어느 방향에서든 접근')
head('APPROACH','성에 닿는 곳이 입구가 된다','원은 도시와 상호작용할 수 있는 거리다. 점선은 설명용이며 실제 필드에서는 선택한 영웅의 경로만 보인다.')
box(42,214,500,520,'#E0E9DA',soft,9)
cx,cy=292,458
circ(cx,cy,125,mint,teal,2);castle(cx,cy+55,1.27)
for j in range(8):
 a=math.pi*j/4;dx=math.cos(a);dy=math.sin(a)
 arrow(cx+198*dx,cy+198*dy,cx+131*dx,cy+131*dy,teal,True)
 circ(cx+125*dx,cy+125*dy,6,wh,teal,2)
hero(cx-155,cy-155,27,False,True)
txt(cx,703,'현재 방향에서 가장 가까운 지점까지 이동',18,ink,'m','b')
for r,(title,sub,steps) in enumerate([
 ('아군 성','우클릭하면 이동한다. 도착해야 실제 배정이 가능하다.',[(29,'접근 전'),(10,'병력 교체'),(30,'수량 확정')]),
 ('적 성','우클릭으로 전력을 비교하고 출발한다. 전투 동안 경영 시간은 멈춘다.',[(31,'공성 준비'),(32,'실시간 전투'),(33,'점령 또는 패배')])]):
 y=231+r*271;txt(587,y,title,22,teal if r==0 else red,'l','b');txt(588,y+38,sub,17,slate)
 for j,(idx,name) in enumerate(steps):
  x=588+255*j;screen(idx,x,y+67,.231);gotoscene(idx,x,y+67,231,158)
  txt(x+115,y+221,'%02d   '%idx+name,16,ink,'m','b')
  if j<2:arrow(x+235,y+132,x+250,y+132)
mapfoot(3)
def routes(key,no,name,sub,rows):
 new(key,'%02d   '%no+name);head('INTERACTIONS',name,sub)
 for x,w,title in [(42,213,'좌클릭 · 선택'),(260,210,'오른쪽 클릭 · 대상'),(475,411,'실행 조건과 결과'),(891,447,'관련 화면')]:
  box(x,208,w,48,ink,None,4);txt(x+16,232,title,17,wh,'l','b')
 for j,(src,dest,detail,steps) in enumerate(rows):
  y=264+59*j
  box(42,y,1296,56,wh if j%2==0 else '#E9EEE6',None,4)
  txt(58,y+28,src,18,ink,'l','b')
  txt(278,y+28,dest,17,teal if dest!='—' else gray,'l','b')
  if dest!='—':arrow(225,y+28,249,y+28,gray)
  txt(491,y+28,detail,16,slate,'l','r',383)
  for k,(idx,label) in enumerate(steps):
   x=897+k*146;box(x,y+8,139,40,mint if k==0 else soft,None,4)
   txt(x+13,y+28,'%02d'%idx,14,teal,'l','g')
   txt(x+83,y+28,label,15,ink,'m','b',90)
   gotoscene(idx,x,y+8,139,40)
 txt(42,758,'대상 칸의 가로선은 별도 대상이 필요 없는 화면이다.  창 안의 버튼은 좌클릭으로 확정하며, 숫자 표시는 해당 장면으로 연결된다.',16,slate)
 mapfoot(no)
cityrows=[
 ('아군 성','같은 성','성 안으로 들어간다. 방문자가 없어도 된다.',[(4,'도시 선택'),(5,'도시 전경'),(23,'도시 상태')]),
 ('도시 유닛','—','현재 등급을 확인하고 모집할 수를 정한다.',[(6,'유닛 상세'),(25,'모집'),(27,'생산 중')]),
 ('생산 대기열','—','훈련 중인 인원을 보고 다음 주문을 넣는다.',[(27,'대기열'),(28,'추가 모집')]),
 ('아군 성','건물','선행 건물과 비용을 확인한다. 공사 중 훈련은 멈춘다.',[(7,'테크트리'),(26,'건설 중')]),
 ('주둔군 유닛','영웅 부대 칸','빈칸이나 같은 유닛에 배정한다. 드래그로도 가능하다.',[(10,'병력 교체'),(30,'수량 선택')]),
 ('직속 부대 칸','출신 성 주둔군','되돌릴 수를 정한다. 확정 전에는 원본이 유지된다.',[(10,'병력 교체'),(30,'수량 선택')]),
 ('방문 영웅','도시의 마법','도착한 한 명에게만 학습 비용과 효과를 보여준다.',[(24,'마법 학습'),(9,'영웅 상세')]),
 ('성물','해당 성','성물을 지닌 영웅이 도착해야 봉헌할 수 있다.',[(13,'성물 봉헌'),(7,'전설 건물')])]
warrows=[
 ('영웅','미확보 시설','도착하면 효과를 얻는다. 이미 확보한 시설은 조회만 한다.',[(3,'발견'),(34,'시설 상태'),(8,'금고')]),
 ('영웅','중립 몬스터','도착해서 교전 여부를 정한다. 승리하면 전리품을 얻는다.',[(11,'조우'),(12,'전리품'),(9,'장비')]),
 ('아군 성','적 성','출발지와 수비대를 비교한다. 원군 예약 인원은 제외한다.',[(15,'원정 편성'),(16,'행군')]),
 ('영웅','적 성','영웅의 병력만 싸운다. 생존자는 출전한 칸으로 돌아온다.',[(31,'공성 준비'),(32,'공성전'),(33,'결과')]),
 ('아군 성','방어 전선','도시별 원군을 예약한다. 목표 성은 한 곳이다.',[(17,'원군 편성'),(18,'방어전')]),
 ('영웅','방어 전선','지휘관 한 명을 배정한다. 전투 중에는 마법을 사용한다.',[(17,'지휘 배정'),(18,'방어전'),(19,'결과')]),
 ('전투 결과','—','공성은 같은 라운드로, 웨이브 방어는 다음 라운드로 간다.',[(33,'공성 결과'),(19,'방어 결과'),(20,'엔딩')]),
 ('게임 메뉴','—','새 게임, 설정과 종료는 플레이 대상 지정에서 분리한다.',[(21,'타이틀'),(22,'설정'),(1,'탐험 시작')])]
routes('economap',4,'도시 안에서 병력과 자원을 다루는 방법','다른 객체가 필요한 명령과 단독으로 열리는 화면을 구분한다. 병력 사진을 직접 끌어서 대상 칸에 놓아도 같은 수량 창이 열린다.',cityrows)
routes('warmap',5,'탐험과 전투는 어디로 이어지는가','거점에는 거점의 정보만 남긴다. 영웅을 먼저 선택한 경우에만 그 영웅과 목표 사이의 행동이 생긴다.',warrows)
new('home','화면 목록')
head('SCREEN INDEX','어디에서 어떤 결정을 내리는가','플레이 중 중심이 되는 화면은 네 곳이다. 선택과 상호작용은 해당 장면에서만 나타난다.')
for k,(title,ids) in enumerate([('필드와 탐험',[1,2,3,34,9,11,12]),('도시와 성장',[4,5,23,6,7,25,27,28,26]),('점령과 방어',[14,31,32,33,15,16,17,18,19]),('방문과 기타 화면',[29,10,30,24,13,8,20,21,22])]):
 x=42+k*329
 txt(x,237,title,24,teal,'l','b');ln(x,266,x+298,266,teal,2)
 for j,i in enumerate(ids):
  y=294+j*47
  if i in [1,5,17,18]:box(x,y-21,299,42,mint,None,4)
  txt(x+10,y,'%02d'%i,17,teal,'l','g')
  txt(x+54,y,items[i-1][0],18,ink,'l','b' if i in [1,5,17,18] else 'r',241)
  ln(x,y+23,x+298,y+23,soft)
  link('s'+str(i),x,y-22,300,44)
txt(42,736,'숫자나 제목을 누르면 해당 장면이 열린다. 초록색은 주요 플레이 화면이다.',17,slate)
txt(1335,736,'그림은 게임 화면, 오른쪽은 설계 메모다.',17,teal,'r','b')
foot(1);end()
new('flow','게임 진행과 화면 흐름')
head('PLAYER FLOW','탐험과 경영은 한 필드에서 동시에 진행된다','플레이어가 시점을 옮기고 도시를 살피는 동안에도 영웅은 이동하고 인구는 늘어난다. 병력은 도시별로 주문한 만큼만 나온다.')
for k,i in enumerate([1,5,17,18]):
 x=43+329*k
 screen(i,x,234,.307)
 txt(x+3,442,'%02d'%i,19,teal,'l','g')
 txt(x+46,442,items[i-1][0],22,ink,'l','b')
 link('s'+str(i),x,231,308,235)
 wrap(x+3,490,['영웅을 직접 움직여 안개를 걷는다. 아군 도시를 열거나 적 도시를 정찰한다.','도시마다 모집 수량을 정한다. 건물을 짓는 동안 그 성의 훈련은 멈춘다.','원정에 쓴 병력을 제외한 뒤 목표 성에 원군과 지휘관을 배정한다.','웨이브마다 목표 성 한 곳에서 한 번 싸운다. 지휘관의 마법으로 전투에 개입한다.'][k],296)
for i in range(3):arrow(353+329*i,322,368+329*i,322,teal)
box(43,614,1293,132,ink,None,7)
txt(75,652,'경영 시간 진행',18,sand,'l','b');txt(287,652,'필드  ↔  도시  ↔  전선 편성',21,wh,'l','b')
txt(75,704,'전투 후 복귀',18,sand,'l','b');txt(287,704,'방어전  →  전사·귀환·함락 판정  →  달라진 필드 또는 결말',21,wh,'l','b')
txt(1304,651,'한 판의 첫 장면은 본성 1곳과 영웅 1명',17,mint,'r')
txt(1304,705,'필드 외 장면은 중반 예시이며 수치는 임시값이다.',17,mint,'r')
foot(2);end()
new('rules','정보 공개와 도시 소유권')
head('VISIBILITY','달샘은 언제 내 전선 편성에 처음 나타나는가','정찰은 적을 볼 수 있게 하고, 점령은 그 도시의 병력을 지휘할 수 있게 한다.')
for k,(state,own,t,desc) in enumerate([('미발견',0,'안개 속','이름, 위치, 클릭 영역 모두 숨김'),('정찰 완료',0,'적 도시','선택한 적 성에서만 수비대 확인'),('점령 완료',1,'아군 도시','주둔군과 달빛 술사 배정 가능'),('재함락',0,'다시 적 도시','도시 등급 유지, 아군 편성에서 제거')]):
 x=42+k*329
 txt(x,226,'%02d'%(k+1),17,gray,'l','g');txt(x+40,226,state,22,ink,'l','b')
 box(x,264,305,151,fog if not k else soft,None,5)
 if k:castle(x+151,374,.84,not own)
 else:
  for j in range(7):circ(x+49+j*34,330+(-1)**j*13,31,'#97A7A6')
 cap(x+151,390,128,t,teal if own else red if k else slate)
 txt(x,449,desc,16,slate,'l','b',305)
 txt(x,502,'전선 편성',17,ink,'l','b');ln(x,524,x+303,524,slate)
 for j,name in enumerate(['브랜포드','돌마루']+(['달샘'] if own else [])):
  y=553+49*j
  if j==2:box(x,y-22,305,45,mint)
  txt(x+12,y,name,17,ink,'l','b');txt(x+285,y,['왕실 기사','석갑병','달빛 술사'][j],16,teal,'r','b');ln(x,y+24,x+303,y+24,soft)
txt(42,734,'시설은 발견 후 필드에, 확보 후 금고에 표시한다. 영웅을 고르고 아군 성 위에 마우스를 올리면 받을 병력이 보인다. 병력은 도착 후에만 옮긴다.',18,teal,'l','b')
foot(3);end()
new('city','도시 내부의 화면 구조')
head('CITY','도시 메뉴를 하단 중앙에 한 줄로 모은다','도시 전경 위는 비워 둔다. 하단 아이콘에 마우스를 올리면 해당 기능의 이름만 표시한다.')
for j,k in enumerate([0,5]):
 x=42+j*660
 txt(x,217,['원격으로 열기','레온이 방문 중'][j],21,teal,'l','b')
 screen(k,x,245,.635);link_city(x,245,.635,bool(j))
 for a,(id,label) in enumerate(city_actions[3*j:3*j+3]):
  X=x+a*210;city_icon(X+32,656,id,.81)
  txt(X+74,656,label,19,ink,'l','b');link('s'+str(id),X,627,196,59)
 txt(x,717,['도시 기능 세 개는 항상 같은 순서로 보인다.','초상 오른쪽은 방문자 전용이다. 성배는 봉헌할 수 있을 때만 보인다.'][j],17,slate)
foot(4);end()
new('wave','한 웨이브의 화면 흐름')
head('WAVE','웨이브마다 하나의 성을 지킨다','필드에서 본 붉은 조준 표식이 편성, 방어전, 결과까지 같은 성을 가리킨다. 아래 예시의 목표는 브랜포드다.')
for k,id in enumerate([4,17,18,19]):
 x=42+k*329
 txt(x,222,['목표 확인','원군 편성','실시간 방어전','수비 결과'][k],21,teal,'l','b')
 screen(id,x,254,.309);link('s'+str(id),x,200,310,228)
 wrap(x,467,['필드와 미니맵에 목표를 표시한다. 탐험 화면 오른쪽 위에만 목표 성과 남은 시간이 보인다.','브랜포드에서 19명, 돌마루에서 6명을 보낸다. 지휘관은 레온 한 명이다.','모든 병력이 한 전장에 모인다. 8초가 지난 현재 아군 20명, 적군 19명이 남았다.','브랜포드를 지켰다. 참전한 25명 중 5명이 전사하고 20명이 돌아간다.'][k],295)
box(42,609,1296,138,ink,None,7)
target(90,678,18);txt(134,677,'브랜포드',23,wh,'l','b')
for k,(t,v) in enumerate([('참전','25명'),('전사','5명'),('귀환','20명'),('도시 소유권','유지')]):
 x=456+k*231;ln(x-116,635,x-116,719,slate)
 txt(x,650,t,17,mint,'m','b');txt(x,696,v,25,sand,'m','b')
foot(5);end()
new('economy','도시 경영과 생산 대기열')
head('CITY ECONOMY','왕실 기사 6명을 주문하고 대수로를 짓는다면','브랜포드에서 1명당 주민 1명과 6 G를 쓰고 5초씩 훈련하는 예시다. 옆 도시의 대기열은 영향을 받지 않는다.')
for j,(id,n) in enumerate([(25,'6명 주문'),(27,'2명 합류'),(26,'건설로 일시 정지'),(7,'완공 후 훈련 재개')]):
 x=42+329*j
 txt(x,212,['0초','10초','10~40초','40~60초'][j],16,teal,'l','b');txt(x+90,212,n,18,ink,'l','b')
 if j<3:screen(-1 if id==27 else id,x,241,.308)
 else:
  box(x,241,308,173,ink,None,5)
  txt(x+22,269,'대수로 완공',16,sand,'l','b')
  txt(x+22,310,'인구   +6   →   +12명 / 분',18,wh,'l','b')
  ln(x+22,335,x+285,335,slate)
  txt(x+22,374,'주둔군   48   →   52명',20,mint,'l','b')
 link('s'+str(id),x,193,309,224)
box(42,445,1296,209,wh,soft,7)
for j,(t,a,b1,c1,d1,e1) in enumerate([('경과','주문 직전','주문 직후','10초','40초','60초'),('주민 수','120','114','115','118','122'),('훈련 중·대기','0','6','4','4','0'),('주둔군','46','46','48','48','52')]):
 y=475+j*49
 for k,v in enumerate([t,a,b1,c1,d1,e1]):
  x=150+212*k
  if j==0:txt(x,y,v,17,slate,'m','b')
  elif k==0:txt(x,y,v,18,ink,'m','b')
  else:txt(x,y,v,22,teal if j==3 else red if k==2 and j==1 else ink,'m','g')
 if j<3:ln(68,y+23,1310,y+23,soft)
txt(43,693,'먼저 모집하면',18,teal,'l','b');txt(238,693,'30초에 6명이 모두 합류한다. 대수로를 그때 착공하면 인구 증가 효과는 60초부터 적용된다.',18,ink)
txt(43,735,'도중에 건설하면',18,teal,'l','b');txt(238,735,'40초부터 인구가 더 빨리 는다. 대신 30초에 전투가 시작되면 새 기사 중 2명만 참전할 수 있다.',18,ink)
foot(6);end()
for i,row in enumerate(items,1):
 name,kind,question,*rest=row
 new('s'+str(i),f'{i:02d}   '+name)
 head(f'{i:02d}    /    '+kind+('    /    검토 제안' if i in (11,12,19,22) else ''),name,question)
 screen(i,42,196)
 if i==2:link('s29',42+358,196+142,124,159)
 if i==29:
  link('s10',42+355,196+128,140,166)
 if i==10:link('s30',42+663,196+163,100,125);link('s30',42+415,196+402,80,94)
 if i==31:link('s32',42+348,196+412,304,53)
 if i==33:link('s2',42+375,196+407,250,49)
 if i==30:link('s10',42+235,196+364,163,48);link('s2',42+412,196+364,353,48)
 if i==5:link_city(42,196,1,True)
 if i==4:link('s5',42+851,196+472,109,39);link('s17',42+580,196+15,142,40)
 if i==7:link('s26',42+724,196+445,219,56);link('s13',42+825,196+279,144,60);link('s5',42+812,196+15,120,39)
 if i==25:link('s5',42+827,196+90,45,45);link('s27',42+465,196+425,362,51)
 if i==26:link_city(42,196,1,True,True)
 if i==27:link_city(42,196,1,True,False,True)
 if i==28:link('s27',42+827,196+90,45,45)
 if i==17:link('s18',42+708,196+453,247,57)
 if i==1:link('s17',42+580,196+15,142,40)
 if i in [23,24,10,6,13]:
  x,y={23:(832,159),24:(894,117),10:(867,110),6:(787,167),13:(782,138)}[i]
  link('s5',42+x-20,196+y-20,40,40)
 for j in range(3):
  y=218+181*j
  ln(1070,y-17,1337,y-17,teal if j==0 else soft,1.4)
  txt(1070,y+12,rest[2*j],20,teal,'l','b')
  n=wrap(1070,y+53,rest[2*j+1],266,16.6,25)
  if n>5:print('OVER',i,j,n)
 for j,dest in enumerate(rest[-1].split(',')):
  x=1070+j*53
  box(x,721,44,32,mint,None,4);txt(x+22,737,'%02d'%int(dest),16,teal,'m','g');link('s'+str(int(dest)),x,721,44,32)
 foot(i+6);txt(776,813,rest[-2],16,slate,'l','b')
 end()
new('queues','두 도시의 생산 대기열')
head('PRODUCTION','같은 60초 동안 두 성에서 벌어지는 일','왕실 기사 6명과 석갑병 4명을 각 성에 주문했다. 두 성 모두 한 명당 5초가 걸린다고 가정한다.')
def tx(t):return 264+t*17
for t in range(0,61,5):
 x=tx(t);ln(x,247,x,571,soft,.9)
 if t%10==0:txt(x,220,str(t)+'초',16,slate,'m','b')
for j,(city_name,troop,queue,amount) in enumerate([('브랜포드','왕실 기사',[(0,10,teal,'훈련'),(10,40,gold,'대수로 건설'),(40,60,teal,'훈련 재개')],6),('돌마루','석갑병',[(0,20,teal,'훈련'),(20,60,soft,'주문 완료')],4)]):
 y=265+177*j
 castle(87,y+54,.63);txt(144,y+15,city_name,20,ink,'l','b');txt(144,y+49,troop,16,slate)
 for start,stop,C,label in queue:
  box(tx(start)+1,y,tx(stop)-tx(start)-2,61,C,None,5);txt((tx(start)+tx(stop))/2,y+30,label,19,wh if C==teal else ink,'m','b')
 txt(235,y+103,'합류',16,slate,'r','b')
 for n,t in enumerate([5,10,45,50,55,60] if not j else [5,10,15,20]):
  circ(tx(t),y+103,20,wh,teal,2);txt(tx(t),y+103,str(n+1),18,teal,'m','g')
 if j:txt(tx(24),y+103,'4명 완료 후 추가 주문 없음',17,slate,'l','b')
box(42,610,1296,135,ink,None,7)
txt(77,654,'30초에 전투가 시작되면',20,sand,'l','b')
txt(400,654,'왕실 기사 2명과 석갑병 4명만 새로 합류해 있다. 훈련이 끝나지 않은 4명은 참전할 수 없다.',18,wh)
txt(77,703,'추가 주문을 내리면',20,sand,'l','b')
txt(400,703,'브랜포드에 3명을 더 주문하면 기존 6명 뒤에 붙는다. 돌마루의 생산 순서에는 영향이 없다.',18,wh)
foot(41);end()
c.save()
import pypdf
doc=pypdf.PdfReader(P/'Entire-World-Wireframes.pdf')
print(len(doc.pages), 'pages',sum(len(q.get('/Annots',[])) for q in doc.pages),'links')
for i,r in enumerate(items):
 assert r[0] in doc.pages[i+11].extract_text(),r[0]
md=['# Entire World 화면 설계 초안 08','', '플레이 중에는 필드, 도시, 전선 편성, 방어전의 네 화면이 중심이다. 아래 번호는 개발 순서나 별도 창의 수가 아니라 장면 식별자다. 수치와 UI는 검토용이다.','', '## 화면 목록','', '| 번호 | 장면 | 형태 | 플레이어가 내릴 판단 |','|---|---|---|---|']
md[4:4]=['## 도시 내부','','- 필드에서 소유한 도시를 열면 전경과 생산 유닛이 먼저 보인다. 하단 중앙의 원형 아이콘을 왼쪽부터 도시 상태, 유닛 상세, 테크트리 순으로 배치한다. 이름은 마우스를 올렸을 때만 표시한다. 유닛 선택은 좌클릭을 쓴다.','- 첫 화면에서 가장 큰 숫자는 현재 이 성에 있는 주둔군이다. 모집 또는 추가 모집을 누른 다음에만 모집 가능 인원과 비용을 보여준다. 진행 중인 주문의 상세도 같은 창에서 확인한다.','- 예약된 원군도 실제 출발 전에는 주둔군에 포함한다. 받을 수 있는 수는 주둔군에서 원군 예약을 뺀 수와 영웅의 남은 지도력 중 작은 값이다.','- 같은 줄에서 방문 영웅의 초상 오른쪽에 병력 교체과 마법 학습을 추가한다. 봉헌 조건이 충족되면 그 옆에 성배가 나타난다. 떠나면 방문 전용 기능은 사라지고 도시 아이콘 세 개만 중앙에 남는다.','- 성벽과 독립적인 유닛 강화는 제외한다. 도시의 사상과 단계에 따라 생산 유닛이 달라진다. 아래 이름과 비용, 수치, 조건은 검토용 예시다.','','| 브랜포드 | I | II | III | IV | V |','|---|---|---|---|---|---|','| 마법 | 민병대 | 경비병 | 룬 검사 | 마검사 | 별빛 수호자 |','| 신앙 | 민병대 | 경비병 | 근위대 | 왕실 기사 | 태양 성기사 |','| 주술 | 민병대 | 경비병 | 영매 | 혼령 기사 | 혼백의 인도자 |','| 고대 | 민병대 | 경비병 | 기공병 | 기관 기사 | 천공의 파수꾼 |','','## 웨이브 진행','','- 웨이브마다 보유 도시 한 곳이 공격 목표가 된다. 필드와 미니맵의 조준 표식, 탐험 화면 오른쪽 위의 성 이름, 편성 및 전투 제목은 같은 목표를 가리킨다.','- 모든 원군은 한 전선으로 합류한다. 지휘관 한 명을 선택하고 최대 8스택으로 한 번만 전투한다. 영웅의 공성전은 방어 웨이브와 분리된다.','- 브랜포드 수비 예시에서는 브랜포드 46명 중 19명, 돌마루 32명 중 6명이 참전한다. 25명 중 5명이 전사하고 20명이 귀환한다.','- 목표 선택 확률과 공개 시점, 패배 시 잔류군의 판정식은 미정이다. 화면 예시에서는 편성 전 목표가 공개된 상태다.','']
md[4:4]="""## 도시 경영과 생산

인구가 늘면 더 많은 병력을 모집할 수 있다. 플레이어가 각 성에 수량을 지정하면 해당 성은 주민과 공유 골드를 써서 한 명씩 훈련한다. 주문을 모두 처리한 성은 다음 명령을 기다린다. 건설 중에는 그 성의 병력 생산이 멈춘다.

### 도시 전경과 모집 창

- 도시 전경에서는 현재 성에 남아 있는 주둔군 수를 중심에 고정한다. 훈련이 끝나지 않은 인원과 이미 출발한 인원은 제외한다.
- 훈련 중에만 숫자 바로 아래 막대를 다음 한 명의 실제 훈련 진행률에 맞춰 채운다. 입성 시 수가 1 증가하며 0.3초간 강조된다. 마지막 한 명까지 도착하면 막대가 사라진다.
- 건설로 중단되면 진행 위치를 보존한 채 정지 표시로 바뀐다. 완공 시 같은 지점에서 재개한다. 주문이 없는 성에는 빈 막대를 남기지 않는다.
- 모집 또는 추가 모집으로 한 단계 들어가면 현재 추가할 수 있는 한도, 수량, 인구, 비용과 시간이 보인다. 기존 주문이 있으면 그 진행량과 남은 인원도 이곳에 표시한다.

### 주문 한 건의 처리 순서

1. 도시에서 모집을 누르고 수량을 정한다. 해당 성, 유닛 종류와 티어, 수량, 자원, 소요 시간을 확인한다. 영웅 방문은 필요 없다.
2. **확정**할 때 인구와 공용 골드를 다시 확인한다. 부족하면 수량 선택으로 돌아가며 차감은 없다. 가능한 경우 주민과 골드를 한 번에 차감하고 그 성의 대기열 끝에 넣는다.
3. **훈련**은 성마다 독립적으로 진행한다. 주문 순서대로 한 명이 완성될 때마다 해당 주둔군에 더한다. 같은 성에 6명과 3명을 주문하면 6명을 먼저 채우고 3명을 더 훈련한 뒤 멈춘다. 다른 성의 주문은 기다리지 않는다.
4. **착공**하면 그 성의 훈련 경과 시간과 남은 수를 보존한다. 예를 들어 5초 중 3초간 훈련했다면 완공 후 2초만 더 필요하다. 이미 나온 병력의 편성과 교환은 계속 가능하다. 완공 후 이중 차감이나 밀린 인원의 일괄 생산은 없다.
5. **승급**하면 이후 주문부터 새 유닛이 열린다. 이미 주문한 유닛과 주둔군은 기존 티어를 유지한다. 주문이 없으면 훈련하지 않는다.

### 밸런스 검토용 가정

- 예시는 도시당 훈련 한 줄과 동시 건설 한 건을 가정한다. 공사 중에는 새 모집 명령도 닫는다. 인구와 골드 성장은 계속된다. 방어전 동안에는 경영 시간이 멈춘다.
- 주민 1명당 분당 0.1 G의 세수가 생긴다고 가정했다. 주민 120명에서 114명으로 줄면 분당 12 G에서 11.4 G로 감소한다. 인구 증가량은 완공한 건물에 따라 변한다.
- 한 명당 주민 1명, 기본 생활 인구 100명을 남기는 예시다. **인구 한도**는 현재 주민 수에서 보호 인구를 빼고 0 이상으로 제한한다. 무한 재주문으로 하한을 우회할 수 없다.
- **모집 가능 수**는 인구 한도와 골드로 지불할 수 있는 인원 중 작은 쪽이다. 왕실 기사는 6 G와 5초가 든다. 120명과 162 G라면 인구 한도 20명, 골드 한도 27명으로 최대 20명이다.
- 실제 수치, 예약 비용의 차감 시점, 보호 인구, 세수 공식, 취소 및 함락 시 미완료 주문 처리는 미확정이다. 출전과 귀환은 이미 뽑은 병력의 위치만 바꾸며 인구를 다시 소모하지 않는다.

### 브랜포드에서 6명을 주문한 경우

| 경과 | 사건 | 주민 | 남은 주문 | 주둔군 |
|---|---|---:|---:|---:|
| 주문 전 | 모집 가능 20명 | 120 | 0 | 46 |
| 0초 | 주민 6명, 36 G 차감 | 114 | 6 | 46 |
| 10초 | 2명 합류 후 60 G로 대수로 착공 | 115 | 4 | 48 |
| 25초 | 공사 15초 남음 | 116 | 4 | 48 |
| 40초 | 완공, 분당 인구 증가 6명에서 12명으로 변경 | 118 | 4 | 48 |
| 60초 | 나머지 4명 합류, 주문 종료 | 122 | 0 | 52 |

### 두 성의 생산은 독립적으로 진행된다

같은 시각에 브랜포드에 왕실 기사 6명, 돌마루에 석갑병 4명을 주문한 별도 예시다. 양쪽 모두 한 명당 5초라면 브랜포드는 5·10·45·50·55·60초에, 돌마루는 5·10·15·20초에 병력이 나온다. 돌마루는 주문을 끝내고 대기한다. 완성 시각은 방어전으로 정지한 시간을 제외한 경영 시간이다. 주문량이 클 때는 개별 칸을 진행 막대와 완료 수 / 총수로 줄여 표시한다.

브랜포드에서 공사 없이 훈련부터 끝내면 30초에 52명이 준비된다. 공사를 10초에 시작하면 같은 시점에 48명만 쓸 수 있지만 인구 증가 효과를 20초 먼저 받는다. 예시는 도중에 방어전으로 전환되지 않는 경우다.

## 건물 선행 조건과 도시 티어

열은 도달할 티어, 각 칸은 직접 건설할 건물이다. 선이 합쳐진 곳은 앞의 건물 모두가 필요하다. 같은 열의 건물은 순서를 고를 수 있다. 필수 건물을 모두 완공하고 추가 조건을 충족한 순간 도시 티어가 오른다. 각 건물의 효과는 완공 즉시 적용된다.

| 목표 | 건물 | 필요한 선행 건물 | 자원 예시 | 공사 시간 | 효과 또는 조건 |
|---|---|---|---|---|---|
| I | 마을 회관 | 없음 | 20 G | 10초 | 시작 도시는 완공 상태 |
| II | 농장 | 마을 회관 | 20 G | 10초 | 인구 증가 |
| II | 훈련소 | 마을 회관 | 30 G | 15초 | II 달성 시 경비병 모집 |
| III | 시장 | 농장과 훈련소 | 35 G | 15초 | 골드 생산 |
| III | 성당 | 농장과 훈련소 | 40 G + 기적 1 | 20초 | 신앙 경로 선택 |
| IV | 상단 회관 | 시장과 성당 | 45 G | 20초 | 세수 증가 |
| IV | 기사단 본부 | 시장과 성당 | 60 G + 기적 1 | 25초 | 지역 점령과 사상 조합 조건 |
| V | 대수로 | 상단 회관과 기사단 본부 | 60 G | 30초 | 분당 인구 증가량 +6명 |
| V | 태양 대성당 | 상단 회관과 기사단 본부 | 90 G + 기적 1 | 45초 | 태양의 성배 봉헌 필요 |

신앙 경로 예시다. III부터 도시마다 하나의 사상을 고른다. 아래에서 사상별 건물은 각 열의 두 번째 건물을 대체한다. 공통 건물과 선행 구조는 유지한다. 특화 자원은 각 사상에 맞춰 바뀐다. 성물만으로 승급하지 않는다.

| 사상 | III | IV | V | 사상 자원 |
|---|---|---|---|---|
| 마법 | 연구탑 | 마검 학당 | 별의 관측소 | 연구 |
| 신앙 | 성당 | 기사단 본부 | 태양 대성당 | 기적 |
| 주술 | 제단 | 접신당 | 영혼의 숲 | 부적 |
| 고대 | 공방 | 기관 공장 | 천공 조선소 | 유물 |

""".splitlines()
table=['## 상호작용 지도','','왼쪽 클릭으로 선택하고 오른쪽 클릭으로 상호작용 대상을 지정한다. 좌클릭만으로는 이동이나 전투가 시작되지 않는다.','','| 선택 / 대상 | 지면 | 아군 영웅 | 아군 성 | 적 성 | 시설·성물 | 중립 몬스터 | 방어 전선 |','|---|---|---|---|---|---|---|---|']
for name,idx,cells in matrix:
 table.append('| '+name+' | '+' | '.join((v[0]+' '+str(v[1])) if v else '—' for v in cells)+' |')
for group in [cityrows,warrows]:
 table+=['','| 선택 | 대상 | 처리 | 화면 |','|---|---|---|---|']
 for src,dest,detail,steps in group:
  table.append('| '+src+' | '+dest+' | '+detail+' | '+' → '.join(str(k)+' '+label for k,label in steps)+' |')
md[4:4]=table+['']
for i,r in enumerate(items,1):md.append(f'| {i:02d} | {r[0]} | {r[1]} | {r[2]} |')
md+=['','## 공통 표시 규칙','','- 미발견 대상은 지도, 미니맵, 클릭 영역, 목록, 금고에서 숨긴다. 잠긴 행이나 보상 문구로 존재를 알리지 않는다.','- 발견한 적 성은 좌클릭으로 정찰한다. 영웅을 선택하고 우클릭하면 공성, 아군 성을 선택하고 우클릭하면 원정을 준비한다. 점령하면 전선에 배정할 수 있고, 함락되면 행 자체가 사라진다.','- 시설은 발견할 때 지도에, 확보할 때 금고에 표시한다. 단순 획득은 플레이를 막지 않는다.','- 선택한 영웅과 아군 도시 한 쌍의 병력을 미리 확인하고, 도착 후에만 병력을 옮긴다. 시설은 자체 정보만 보인다. 개별 영웅의 파견 버튼은 두지 않는다.','- 다음 웨이브 카운트다운은 메인 탐험 화면 오른쪽 위에 한 번만 표시한다. 탐험 중 선택을 바꿔도 유지하며, 별도 창이나 하위 화면이 열리면 숨긴다. 창을 닫으면 경과한 시간을 반영한다. 경영 중에는 도시와 편성 창을 열어도 시간이 흐른다. 방어전에서는 경영을 멈추고 목표 성 한 곳에서만 전투를 진행한다.','- 설명은 설계 주석이다. 게임 화면은 위치, 초상화, 전신 그림, 수량, 진행도, 진영 변화로 의미를 전달한다.','']
for i,r in enumerate(items,1):
 md+=['## %02d   '%i+r[0],'',r[2],'']+['- **'+r[j]+'**  '+r[j+1] for j in (3,5,7)]+['','연결 장면  '+', '.join(f'{int(k):02d} {items[int(k)-1][0]}' for k in r[-1].split(',')),'']
(P/'Entire-World-Screens.md').write_text('\n'.join(md),encoding='utf-8')
