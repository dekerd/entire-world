from pathlib import Path
import argparse
import math, random
from reportlab.pdfgen.canvas import Canvas
from reportlab.pdfbase import pdfmetrics as fm
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.colors import HexColor
for n,font in [('r','malgun'),('b','malgunbd'),('g','georgiab'),('i','georgiai')]:
 fm.registerFont(TTFont(n,'C:/Windows/Fonts/'+font+'.ttf'))
parser=argparse.ArgumentParser(description='Entire World 화면 설계서')
parser.add_argument('--captures',type=Path,help='UE -EWRealmChecks 실행으로 생성한 Saved 폴더')
parser.add_argument('--conquest',type=Path,help='UE -EWRealmChecks -EWConquestChecks로 기록한 Saved 폴더')
parser.add_argument('--belfry',type=Path,help='UE -EWRealmChecks로 기록한 검은 종탑 화면의 Saved 폴더')
parser.add_argument('--wilds',type=Path,help='UE -EWRealmChecks -EWWildsChecks로 기록한 서식 영지와 모집 화면의 Saved 폴더')
args=parser.parse_args()
captures,conquest,belfry=args.captures,args.conquest,args.belfry
P=Path('output/pdf')
P.mkdir(parents=True,exist_ok=True)
W,H=1380,848
c=Canvas(str(P/'Entire-World-Wireframes.pdf'),pagesize=(W,H),pageCompression=1)
c.setTitle('Entire World   /   화면 설계 초안 16')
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
def top(back=False,show_wave=False,gold_now=162,city=False,start=False):
 box(16,15,344,40,wh,slate,6)
 for j,(k,v) in enumerate(zip(['coin','book','sun','scroll','gem'],[gold_now,2,1,0,3])):
  X=39+j*65+(9 if j else 0);ico(X,35,k);txt(X+17,35,v,17,ink,'l','b')
 if show_wave:
  box(735,15,197,40,ink,None,6)
  txt(833,35,'다음 웨이브까지 7턴' if start else '다음 웨이브까지 1턴',16,wh,'m','b')
  box(392,15,149,40,wh,teal,6);txt(466,35,'달샘 집결' if start else '달샘 출병',16,teal,'m','b')
 if city:
  txt(500,35,'브랜포드',22,ink,'m','b');txt(579,35,'4단계',15,teal,'m','b')
  box(896,15,38,40,wh,slate,6);ico(915,35,'menu')
  b(947,15,38,'×',False,40)
  return
 if back:b(812,15,120,'필드로' if back==True else back,False)
 else:
  box(580,15,142,40,wh,ink,6);ico(605,35,'sun');txt(631,35,'턴 종료',16,ink,'l','b')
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
  cap(834,128,105,'달샘',teal if captured else red)
  if not captured:ico(834,311,'blade',red,1.1)
 castle(290 if dis else 420,290,1.17)
 cap(290 if dis else 420,128,112,'브랜포드',teal)
 if site:
  gem(630,230,32,wh,teal);ico(630,230,'cup',ink,1.4)
 if sel:
  circ(510,328,23,None,teal,2.6)
 soldier(510,329,1.24)
 if sel:gem(510,251,7,gold)
 top(show_wave=not overlay,start=start);mini(sel,dis,captured,start)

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
city_actions=[(7,'도시 발전'),(25,'병력 모집'),(35,'영웅 모집'),(10,'병력 교체'),(24,'마법 학습'),(13,'성물 봉헌')]
def action_pos(visit):
 return list(zip([80,139,198,304,363,422] if visit else [189,251,313],city_actions))
def city_icon(x,y,id,scale=1):
 c.saveState();c.translate(x,-y);c.scale(scale,scale)
 guest=id in (10,24,13)
 C=teal if guest else ink
 circ(0,1.6,32,ink);circ(0,0,31,mint if guest else wh,teal if guest else ink,1.8)
 circ(0,0,27,None,teal if guest else gold,1.15)
 if id==25:
  soldier(-6,16,.69);circ(13,10,9,teal);ln(8,10,18,10,wh,2);ln(13,5,13,15,wh,2)
 if id in (6,35):
  poly([(-13,-1),(-10,-10),(-3,-14),(6,-13),(13,-7),(14,12),(5,15),(3,4),(-7,6),(-7,14),(-13,11)],C)
  poly([(-16,-5),(8,-5),(4,0),(-9,2)],gold,C)
  ln(-10,4,-10,11,wh,1.4);ln(-6,-12,-9,-18,C,2.5)
  poly([(-9,-18),(3,-21),(14,-16),(17,-9),(6,-14),(-8,-14)],gold,C)
 if id==35:
  circ(13,10,9,teal);ln(8,10,18,10,wh,2);ln(13,5,13,15,wh,2)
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
def playcity(visit=True,building=False,recruited=False):
 num=52 if recruited or building else 46
 landscape();top(city=True,gold_now=71 if building else 126 if recruited else 162)
 poly([(472,355),(526,355),(642,563),(352,563)],sand)
 box(0,47,75,407,ink,None)
 box(0,454,1000,109,wh,ink)
 txt(66,476,'성 병력',15,ink,'m','b');txt(66,501,str(num)+'명',21,teal,'m','b');b(17,521,98,'영지',False,29)
 for j in range(8):
  X=191+106*j
  box(X-49,463,98,90,mint if j==0 and recruited else bg,teal if not j else soft,5)
  if not j:
   soldier(X-4,507,.75);txt(X,518,'왕실 기사',12,ink,'m','b');txt(X,539,str(num)+'명',16,teal,'m','b')
  else:txt(X,508,str(j+1),15,slate,'m','b')
 if building:
  box(94,391,276,50,ink,None,6);txt(117,415,'대수로',17,wh,'l','b');txt(346,415,'건설 중   1턴',16,sand,'r','b')
 for Y,(id,label) in action_pos(visit):city_icon(37,Y,id,.87)
 if visit:hero(37,251,19)
def link_city(x,y,scale,visit,building=False,recruited=False):
 for Y,(id,label) in action_pos(visit):
  if building and id==25:continue
  dest=28 if recruited and id==25 else id
  link('s'+str(dest),x+scale*9,y+scale*(Y-28),56*scale,56*scale)
 link('s6',x+scale*142,y+scale*463,98*scale,90*scale)
 link('s37',x+scale*17,y+scale*521,98*scale,29*scale)
 if building:link('s7',x+scale*94,y+scale*391,276*scale,50*scale)
 link('s4',x+scale*947,y+scale*15,38*scale,40*scale)
def city_dialog(title,x,y,w,h):
 landscape();top(city=True);dialog(title,x,y,w,h)
def recruit(maximum=False):
 limit,n,residents,money=(14,14,114,126) if maximum else (20,6,120,162)
 landscape();top(city=True,gold_now=money);dialog('병력 모집',121,109,758,345)
 txt(614,143,f'현재 인구 {residents}명',17,ink,'m','b')
 soldier(264,309,2.55);txt(270,346,'왕실 기사',24,ink,'m','b');txt(270,378,'4단계',16,teal,'m','b')
 txt(270,410,'공격 11    체력 96    사거리 96',15,slate,'m','b')
 ln(415,194,415,428,soft)
 txt(465,226,'모집 인원',18,ink,'l','b');txt(825,226,f'{n} / {limit}명',29,teal,'r','b')
 ratio=(n-1)/(limit-1)
 bar(476,274,338,ratio,teal,soft,6);circ(476+338*ratio,277,10,wh,teal,3)
 txt(465,329,'모집 비용',17,slate,'l','b');txt(606,329,f'인구 {n}명',17,ink,'l','b');ico(731,329,'coin');txt(752,329,f'{n*6}골드',17,ink,'l','b')
 b(465,373,362,f'{n}명 모집',True,51)
def tech(done=False):
 box(0,0,1000,563,bg);top(city=True,gold_now=128)
 txt(27,91,'도시 발전',22,ink,'l','b');txt(167,91,'인구 120명     +6명 / 턴      가용 20명      +12골드 / 턴',14,slate,'l','b')
 b(627,72,139,'고유 길드',False,36);b(777,72,139,'특화 건물',False,36);b(947,72,38,'×',False,36)
 ln(23,120,977,120,soft)
 xs=[82,221,497,689,881]
 for j,x in enumerate(xs):txt(x,139,str(j+1)+'단계',15,teal if j==3 else gray,'m','b')
 ln(137,233,149,233,teal,2);ln(149,188,149,276,teal,2)
 for row in (188,276):
  ln(149,row,161,row,teal,2);ln(282,row,296,row,teal,2)
 ln(296,177,296,391,slate,1.5)
 def card(x,y,w,title,sub,built=False,active=False,locked=False):
  fill,edge,col=(sand,gold,ink) if active else (teal,teal,wh) if built else (wh,soft,gray) if locked else (wh,slate,ink)
  box(x-w/2,y-23,w,46,fill,edge,5,1.4)
  txt(x,y-9,title,14,col,'m','b',w-10);txt(x,y+10,sub,12,col,'m','r',w-10)
 card(xs[0],233,111,'사슴성채','기존 건물',True,done)
 for y,name in [(188,'개척농장'),(276,'근위훈련소')]:card(xs[1],y,122,name,'완공',True)
 for x,name in zip(xs[:2],('민병대','경비병')):txt(x,318,name,14,slate,'m','b')
 ln(28,340,277,340,soft)
 txt(28,362,'신앙 학파 선택됨',15,teal,'l','b')
 txt(28,390,'공통 건물과 학파 건물을 함께 완공',13,slate)
 rows=[
  ('공통',None,('장터','상단회관','대수로'),('완공','완공','60골드')),
  ('마법','book',('왕립성당','기사단마당','일식계 성궤'),('측량 근위대','일식 방패대','해를 재는 기사단')),
  ('신앙','sun',('왕립성당','기사단마당','열세 번째 방패'),('맹세 근위대','왕실 기사','태양 성기사')),
  ('주술','scroll',('왕립성당','기사단마당','이름을 삼키는 종'),('잿이름 근위대','장송 기수','주인 없는 태양')),
  ('고대','gem',('왕립성당','기사단마당','앞뒤 없는 성문'),('경첩 근위대','접문 기사','두 곳의 문지기'))]
 for i,(label,symbol,buildings,units) in enumerate(rows):
  y=177+i*53.5
  ln(296,y,312,y,slate);gem(296,y,3,teal if i==2 else wh)
  if symbol:ico(328,y,symbol,s=.85)
  txt(366,y,label,15,teal if i==2 else ink,'m','b')
  for j,x in enumerate(xs[2:]):
   ln(x-105,y,x-88,y,teal if i==2 else soft,2)
   card(x,y,174,buildings[j],units[j],i in (0,2) and j<2,not done and i==0 and j==2,i not in (0,2))
 box(25,432,950,108,ink,None,7)
 if done:
  txt(54,466,'사슴성채',21,wh,'l','b');txt(54,505,'도시의 중심   ·   주민 10명당 매일 1골드',16,mint)
  txt(834,487,'기존 건물',19,mint,'m','b')
 else:
  txt(54,466,'대수로',21,wh,'l','b');txt(54,505,'기본 인구 증가량    +6 → +12명 / 턴',16,mint)
  txt(430,466,'다음 날 완공',17,wh,'l','b');txt(430,505,'건설 중 모집 불가',16,sand)
  b(724,460,219,'건설 시작 (60골드)',False,52)
def magic():
 city_dialog('마법 학습',74,83,852,407)
 hero(155,211,37);txt(212,201,'레온',23,ink,'l','b');txt(212,231,'Lv. 8',17,teal,'l','g')
 for j,(k,s,st) in enumerate([('shield','수호의 빛','학습 가능'),('sun','여명','습득함'),('cup','태양의 축복','전설 단계')]):
  y=293+j*63;box(115,y-27,366,54,mint if not j else bg,teal if not j else soft,5)
  ico(149,y,k,ink,1.25);txt(183,y,s,18,ink,'l','b');txt(458,y,st,15,teal if not j else slate,'r','b')
 ln(510,179,510,456,soft,1.5)
 gem(703,229,47,sand);ico(703,229,'shield',ink,2.2)
 txt(703,306,'수호의 빛',24,ink,'m','b');txt(703,353,'아군 한 부대의 피해를 5초간 30% 줄인다.',16,slate,'m')
 b(560,401,286,'배우기 (30골드)')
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
 box(86,80,828,459,wh,ink,7)
 txt(121,117,'70일차 밤',18,ink,'l','b');txt(500,117,'적 군단의 공세가 시작되었습니다',23,ink,'m','b')
 txt(877,117,'방어 목표  브랜포드',16,teal,'r','b')
 ln(121,145,879,145,soft)
 txt(121,169,'외부신 군단',18,red,'l','b');txt(877,169,'24명',20,red,'r','b')
 army(257,223,[4,4,4,4,3,3,2],True)
 ln(121,277,879,277,soft)
 hero(164,316,29,False,True);hero(319,316,24,True)
 txt(215,316,'레온',17,teal,'l','b');txt(361,316,'세린',17,slate,'l','b')
 txt(570,316,'직속 18명 + 주둔 7명',16,slate,'m','b');txt(877,316,'출전 병력   25명',20,teal,'r','b')
 army(217,399,[10,8,4,3,0,0,0,0])
 b(129,457,150,'돌아가기',False,53);b(518,457,358,'영웅 레온을 출전시켜 방어하기',True,53)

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
  city_dialog('유닛 상세',181,133,638,291);txt(727,167,'4단계',16,slate,'m','b')
  soldier(287,354,2.5);txt(287,388,'왕실 기사',18,ink,'m','b');ln(384,229,384,396,soft)
  for j,(t,v) in enumerate([('공격력','11'),('체력','96'),('사거리','96')]):
   Y=249+j*56;txt(436,Y,t,18,slate,'l','b');txt(750,Y,v,24,ink,'r','g')
   if j<2:ln(436,Y+28,751,Y+28,soft)
 if i==7:tech()
 if i==23:tech(True)
 if i==24:magic()

 if i==0:playcity(False)
 if i==25:recruit()
 if i==26:playcity(True,True)
 if i==27:playcity(recruited=True)
 if i==28:recruit(True)
 if i==8:
  field(overlay=True);dialog('공유 금고')
  for j,(k,t,N) in enumerate(zip(['coin','book','sun','scroll','gem'],['골드','연구','기적','부적','유물'],[162,2,1,0,3])):
   X=272+j*114;ico(X,215,k,ink,1.5);txt(X,253,t,17,slate,'m','b');txt(X,295,N,24,ink,'m','g')
  ln(219,332,780,332,soft);txt(246,368,'세수',17,slate);txt(746,368,'+14골드 / 턴',18,teal,'r','b')
  txt(246,411,'브랜포드',17,slate);txt(746,411,'+12골드 / 턴',18,teal,'r','b')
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
  txt(147,179,'브랜포드    성 병력 46명',19,ink,'l','b')
  txt(837,179,'받을 수 있는 병력 30명',17,teal,'r','b')
  for j in range(8):
   X=185+90*j;box(X-38,209,76,86,bg,soft,5)
   if j==0:unit(X,252,'',46)
   else:txt(X,252,j+1,18,gray,'m','b')

  hero(169,352,26);txt(213,350,'레온',21,ink,'l','b');txt(312,350,'지도력   0 / 30',17,teal,'l','b')
  for j in range(8):
   X=185+90*j;active=i!=29 and j==3
   box(X-38,406,76,86,mint if active else bg,teal if active else soft,5)
   txt(X,449,'+' if active else j+1,22,teal if active else gray,'m','b')
  if i==10:arrow(185,261,457,429,teal,True)
  if i==30:
   c.saveState();c.setFillColor(color(ink));c.setFillAlpha(.56);c.rect(0,-563,1000,563,fill=1,stroke=0);c.restoreState()
   box(203,135,594,304,wh,ink,7,2)
   unit(272,202,'');txt(333,187,'왕실 기사',22,ink,'l','b')
   txt(333,226,'브랜포드   →   레온 4번 칸',17,slate)
   txt(749,205,'12 / 30명',26,teal,'r','b')
   b(235,270,44,'',False);ln(248,290,266,290,teal,2);b(721,270,44,'+',False)
   bar(298,286,404,12/30,teal,soft,8);circ(298+404*12/30,290,11,gold,ink)
   txt(500,333,'40%',17,teal,'m','b')
   b(235,364,163,'취소',False,48);b(412,364,353,'12명 배정',True,48)
 if i==29:
  field(True)
  box(307,122,226,53,wh,teal,6,2)
  txt(326,148,'왕실 기사',17,ink,'l','b');txt(513,148,'최대 30명',18,teal,'r','b')
  poly([(410,175),(430,175),(420,185)],teal)
  arrow(502,314,460,283,teal,True)
 if i==31:
  fieldBase();top(back='필드로')
  dialog('공성 준비',52,78,896,412)
  hero(152,228,54,False,True);txt(236,209,'레온',25,ink,'l','b');txt(236,252,'직속 부대  23명',18,teal,'l','b')
  castle(667,269,.91,True);txt(757,209,'달샘',25,ink,'l','b');txt(757,252,'수비대  11명',18,red,'l','b')
  txt(236,282,'동시 공격 12명',15,slate,'l','b');txt(757,282,'달빛 낙하',15,slate,'l','b')
  txt(500,272,'VS',31,ink,'m','g')
  for j in range(8):
   X=105+46*j
   box(X-20,308,40,63,wh if j in (0,3) else bg,teal if j in (0,3) else soft,4)
   if j in (0,3):
    soldier(X,350,.73);txt(X,361,12 if j==0 else 11,14,teal,'m','g')
   else:txt(X,340,j+1,14,gray,'m','g')
  for j,n in enumerate([2,3,3,3]):unit(595+78*j,338,'',n,True,True)
  txt(423,392,'첫 점령 시 달빛 술사 3명 귀순',17,teal,'m','b');b(348,412,304,'공성 시작',True,53)
 if i==32:
  fieldBase();castle(867,337,1.7,True);cap(868,374,114,'달샘',red)
  box(192,20,616,71,wh,ink,6)
  txt(231,53,'달샘 공성전',23,ink,'l','b')
  for X,name,col in [(512,'23명',teal),(583,'VS',gray),(652,'11명',red)]:txt(X,53,name,18,col,'m','b')
  bar(224,76,554,23/34,teal,red,6)
  for x,y,n,hostile in [(395,271,12,False),(450,361,11,False),(564,215,2,True),(670,215,3,True),(564,357,3,True),(670,357,3,True)]:
   C=red if hostile else teal
   circ(x,y,30,None,C,2);soldier(x,y,1.83,hostile,hostile);cap(x,y+25,47,n,C)
  box(150,107,342,320,None,teal,4,2);arrow(365,263,267,181,teal,True)
  box(0,443,1000,120,ink);hero(80,503,39);army(188,503,[12,0,0,11,0,0,0,0])
  b(807,473,176,'배치 완료 · 전투 시작',True,58)
 if i==33:
  fieldBase();top(back='필드로');dialog('공성 결과',192,82,616,400)
  castle(500,269,.92);txt(500,309,'달샘 점령',28,teal,'m','b')
  txt(500,349,'달빛 술사 3명 귀순    ·    레온 합류',19,teal,'m','b')
  txt(500,380,'생존  16명      전사  7명      적 처치  11명',17,ink,'m','b')
  b(232,407,246,'세계 지도로',False,49);b(499,407,269,'귀순 병력 편성',True,49)
 if i==35:
  city_dialog('주점',203,130,594,300)
  hero(333,300,72,True)
  txt(441,245,'세린',25,ink,'l','b');txt(589,245,'Lv. 1',18,slate,'l','b')
  txt(441,309,'지도력  23',18,ink,'l','b');txt(610,309,'마법  가속',18,teal,'l','b')
  b(438,351,290,'영웅 모집 (60골드)',True,51)
 if i==36:
  field()
  gem(658,306,28,wh,teal);ico(658,306,'sun',teal,1.2)
  cap(658,247,109,'밀밭',teal)
  box(328,434,654,114,wh,teal,6)
  txt(352,457,'밀밭',21,ink,'l','b')
  txt(352,492,'턴당 인구 +2명',17,teal);txt(352,526,'이주 인구  5명',15,slate)
  ln(566,449,566,534,soft)
  txt(600,473,'브랜포드 관할',18,teal,'l','b');txt(600,510,'이주 가능  20명',16,slate)
  b(798,467,149,'5명 이주',True,46)
 if i==37:
  city_dialog('도시 영지    2',90,90,820,392)
  txt(413,124,'턴당 인구  +12명',18,teal,'l','b');txt(675,124,'턴당 골드  +12',18,ink,'l','b')
  ln(484,182,484,456,soft)
  for j,(name,n,bonus) in enumerate([('밀밭',1,'턴당 인구 +2명'),('풍차',1,'농업 인구 증가량 +50%')]):
   y=201+j*43
   txt(124,y,name+'  × '+str(n),18,ink,'l','b');txt(241,y,bonus,16,slate)
  for j,(name,need,bonus) in enumerate([('곡창 지대','밀밭 1/1     풍차 1/1','도시 인구 증가량 2배'),('철의 왕국','철광산 0/1     대장간 0/1','근접 유닛 공격력 +30%'),('기사단','목장 0/1     기사단 성채 0/1','4단계 이상 유닛 체력 +50%')]):
   y=193+j*95
   txt(519,y,name,18,ink,'l','b');txt(868,y,'미완성' if j else '활성',15,slate if j else teal,'r','b')
   txt(519,y+28,need,16,ink);txt(519,y+55,bonus,16,slate if j else teal)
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
  field(False,False,True,True,overlay=True);dialog('아군 증원',114,79,772,411)
  castle(257,258,.74);castle(742,258,.74)
  txt(257,289,'브랜포드',21,teal,'m','b');txt(742,289,'달샘',21,teal,'m','b')
  arrow(371,216,619,216,slate,True);txt(500,186,'12초',17,slate,'m','b');txt(500,323,'증원',21,gray,'m','b')
  b(172,323,38,'-',False);b(309,323,38,'+',False);txt(259,341,'19',25,teal,'m','g');txt(740,341,'27',25,teal,'m','g')
  txt(256,394,'잔류  4',16,slate,'m');txt(742,394,'도착 시 예상',16,slate,'m');b(378,417,244,'출발')
 if i==16:
  field(False,False,True,True)
  for j in range(12):ln(304+j*40,334,330+j*40,334,teal,3)
  cap(834,335,150,'증원군 도착',teal)
  box(507,448,452,90,wh,teal,5);unit(565,492,'',19,False,False);txt(623,493,'증원군 19명',21,teal,'l','b');b(795,474,145,'도시 열기')
 if i==17:plan()
 if i==18:fight()
 if i==19:
  landscape();dialog('70일차 밤',186,74,628,414)
  castle(500,254,.98);txt(500,291,'방어전 승리',26,teal,'m','b');txt(500,330,'브랜포드   ·   레온',18,ink,'m','b')
  ln(247,356,751,356,soft)
  txt(392,389,'전사   5명',19,red,'m','b');txt(604,389,'귀환   20명',19,ink,'m','b')
  b(373,425,254,'다음 날')
 if i==20:
  landscape();box(267,103,466,358,wh,ink,6);ico(500,169,'cup',ink,2.5)
  txt(500,247,'세계 통일',37,ink,'m','b');txt(500,307,'점령  3 / 3       최후 방어 성공',18,teal,'m','b')
  b(308,374,177,'타이틀',False);b(513,374,177,'새 게임')
 if i==21:
  landscape();txt(500,34,'ENTIRE WORLD',44,ink,'m','g')
  b(361,391,278,'새 게임');b(361,444,278,'설정',False);b(361,497,278,'종료',False)
 if i==22:
  field(overlay=True);dialog('설정',218,90,564,394)
  for j,(t,s) in enumerate([('음량',.7),('화면 크기',.5),('마우스 감도',.35)]):
   y=204+56*j;txt(264,y,t,18,ink,'l','b');bar(436,y-3,268,s);circ(436+268*s,y,9,wh,teal,2)
  b(258,402,211,'게임 종료',False);b(530,402,211,'돌아가기')


raw="""세계 필드|기본 화면|다음에 어디로 갈지 지형과 안개를 보고 고른다.|상단|왼쪽에는 자원, 오른쪽에는 편성과 메뉴를 둔다. 필드 오른쪽 위에 다음 웨이브까지 남은 턴을 표시한다.|필드|본성 한 곳과 영웅 한 명으로 시작한다. 집결 부대는 첫날, 방어 목표와 병력은 매주 4일째에 보인다.|하단|왼쪽에 미니맵, 그 옆에 보유 영웅만 둔다. 아무것도 선택하지 않으면 나머지는 비워 둔다.|초상화 또는 영웅 선택|02,04,08,17,22
영웅 선택과 이동|필드 상태|왼쪽 클릭으로 영웅을 선택하고 오른쪽 클릭으로 대상을 정한다.|선택|한 번 누르면 하단에 부대가 보인다. 영웅을 더블클릭하면 상세창을 연다.|이동과 방문|하루 이동력은 12다. 이동 거리를 누적해 480마다 1을 쓴다. 아군 성마다 하루 한 번 방문하면 전부 회복한다.|공격|발견한 적 성을 우클릭하면 선택한 영웅과 성 한 쌍의 공성 준비가 열린다. 출발 전까지 인원은 변하지 않는다.|좌클릭 선택   ·   우클릭 대상|29,10,31,34,03
거점 발견|필드 상태|안개 너머에 무엇이 있었는지 영웅의 이동으로 알아낸다.|발견 전|미탐험 지형은 안개로 덮는다. 거점의 이름, 좌표, 보상, 클릭 영역도 만들지 않는다.|발견 후|대상이 보이면 작은 표식을 둔다. 커서를 올린 대상 한 곳에만 이름을 붙인다.|도착 후|시설은 확보 상태로 바뀐다. 몬스터는 교전으로, 성물은 획득 연출로 연결한다.|발견한 대상에 직접 접근|02,11,12
아군 도시 선택|필드 상태|어떤 유닛이 몇 명 대기 중인지 필드에서 바로 확인한다.|필드|발견한 성 위에 이름표를 띄운다. 소유 세력에 따라 색이 바뀐다.|하단 중앙|도시 전경과 단계, 생산 유닛 전신과 대기 인원을 왼쪽부터 읽는다.|오른쪽 끝|성과 이름표를 더블클릭하면 도시 전경이 열린다. 적 도시는 수비대만 확인할 수 있다.|도시 더블클릭 또는 입장|05,06,01
도시 전경|전체 화면 창|이 성의 주둔군 규모와 구성을 먼저 확인한다.|도시 안으로|도시 이름과 단계는 상단 중앙에 고정한다. 하위 창 제목은 기능명만 표시한다. 우측 상단 ×는 성 전체를 닫고, 안쪽 ×와 Esc는 한 단계씩 닫는다.|주둔군이 중심|현재 성에 있는 46명을 가장 크게 표시한다. 여덟 칸에 전신 그림과 인원수를 표시한다. 추가 모집 가능 인원과 비용은 모집 창에서만 보여준다.|방문 중에만|초상 아래쪽은 병력 교체와 마법 학습이다. 봉헌은 조건이 맞을 때만 보인다. 모집과 건설에는 방문이 필요 없다.|모집을 눌러 수량과 비용 확인|07,25,35,06,10
유닛 상세|상세 창|선택한 유닛의 현재 능력치를 확인한다.|진입|유닛이 있는 슬롯을 우클릭한다.|선택한 유닛|전신, 단계와 능력치, 고유 기술과 모집 조건을 읽는다. 같은 도시 출신이라도 실제 선택한 단계의 값을 쓴다.|닫기|직전 대상과 위치로 돌아간다. 다른 사상에서 무엇이 되는지는 도시의 테크트리에서 비교한다.|닫으면 원래 화면으로 복귀|05,09,10,14
도시 발전|도시 하위 페이지|어떤 건물을 먼저 지어야 이 성의 다음 티어가 열릴까?|열과 연결선|두 기초 건물을 완공하면 3단계로 가는 길이 열린다. 금색 테두리가 선택한 건물이다.|사상별 경로|3단계부터 공통 건물과 네 학파가 한꺼번에 보인다. 각 열의 공통 건물과 선택한 학파 건물 하나가 모두 필요하다.|공사 결정|대수로는 60골드를 쓰고 착공한 다음 날 완공된다. 건설 중인 도시에서는 새로 모집할 수 없다. 필수 건물과 조건을 모두 갖춰야 다음 티어가 열린다.|공사 중에도 다른 성은 모집 가능|23,26,13,05,08
공유 금고|상세 창|지금 가진 자원과 실제로 적용 중인 효과를 확인한다.|진입|자원 띠를 누른 경우에만 자원 이름과 상세 수입을 펼친다.|가운데|골드와 네 사상 자원을 같은 순서로 배치한다. 성배는 영웅 개인 소지품이다.|아래쪽|확보한 시설의 효과만 표시한다. 미발견 제재소나 채석장의 존재를 미리 알려주지 않는다.|닫으면 직전 화면으로 복귀|01,05
영웅 상세와 장비|상세 창|이 영웅을 어디에 투입할지 능력과 소지품으로 판단한다.|왼쪽|선택한 영웅 한 명의 초상, 레벨, 경험치 진행도를 놓는다.|오른쪽|장비, 실물 성물, 습득한 마법을 슬롯으로 구별한다. 비어 있는 슬롯은 실제 수용량에만 쓴다.|상호작용|아이템을 선택해야 효과가 열린다. 도시 방문과 전선 지휘는 각각 해당 상황에서만 조작한다.|영웅 더블클릭으로 열고 선택한 영웅으로 복귀|02,06,24,10,13
방문 영웅과 주둔군|두 대상의 창|성에 도착하면 주둔군 사진을 영웅의 여덟 칸 중 원하는 곳으로 옮긴다.|두 대상|영웅이 성에 도착하면 병력 교체 창이 열린다. 위쪽은 클릭한 성, 아래쪽은 선택한 영웅이다.|끌어 놓기|유닛 사진을 끌면 받을 수 있는 칸이 밝아진다. 빈칸에는 새 부대를 만들고 같은 출신과 등급끼리는 합친다.|인원 결정|놓은 뒤 비율 바로 인원을 고른다. 영웅의 부대를 방문한 도시로 끌어 돌려보낼 수도 있다.|사진 또는 4번 칸을 누르면 수량 선택|30,02,29,05
중립 몬스터 조우|두 대상의 창|지금 교전할지 돌아갈지 결정한다.|진입|직접 만난 몬스터가 있을 때만 열린다. 모든 중립 거점을 전투로 만들지는 않는다.|좌우|현재 영웅과 상대 한 무리만 보여준다. 조우한 대상의 전력은 양쪽에 같은 단위로 쓴다.|결정|이탈과 교전을 양쪽에 둔다. 교전 시 전장에서 부대를 배치하고 전투 시작을 누른다. 전투 중 지휘 기술을 한 번 쓸 수 있다.|교전 후 같은 위치로 복귀|12,02
전리품과 성장|일시 표시|전투나 탐험으로 달라진 점을 보고 바로 다음 행동을 한다.|발생 위치|획득한 아이콘이 영웅에서 보관 위치로 이동한다. 자원은 상단, 경험치는 해당 초상화로 간다.|변화|레벨 상승과 새 아이템만 잠깐 강조한다. 그림은 획득한 보상을 펼쳐 본 경우다.|종료|단순 획득은 자동으로 사라진다. 교체가 필요할 때만 장비 상세로 이어진다.|결과를 닫느라 이동이 끊기지 않음|09,02
성물 봉헌|두 대상의 창|전설 건물의 조건을 채우기 위해 성물을 봉헌할지 결정한다.|진입 조건|알맞은 성물을 가진 영웅이 방문하면 왼쪽에 성배 아이콘이 생긴다. 테크트리의 마지막 칸에서도 같은 창을 연다.|가운데|영웅, 성물, 성 순서로 한 줄에 놓는다. 다른 장수나 성물 목록은 끼워 넣지 않는다.|결과|봉헌하면 성물이 소모되고 태양 대성당 건설 조건 하나가 충족된다. 나머지 건물과 자원, 건설 시간도 필요하다.|봉헌 후 건물 조건을 갱신|05,07,09
적 도시 정찰|필드 상태|적 성을 좌클릭하면 알려진 수비대만 살핀다.|발견 전|안개 속 성은 목표로 지정할 수 없다. 클릭 영역도 없다.|발견 후|성의 모습과 수비 유닛이 하단에 보인다. 다른 객체의 명령은 여기에 두지 않는다.|공성 경로|영웅을 선택한 뒤 이 성을 우클릭하거나 침공 예고에서 정찰을 마친 성의 공성 준비를 연다.|정찰은 선택만 바꾼다|31,15,02,04
증원 편성|두 대상의 창|본성에 남길 병력과 새 성에 보낼 병력을 정한다.|출발지|아군의 다른 성을 선택한다. 높은 단계의 주둔군부터 보낸다.|이동|두 성을 잇는 길과 소요 시간, 인원을 확인한다. 출발한 병력은 원래 성의 주둔군에서 빠진다.|도착지|정원을 초과하면 출발하지 않는다. 도착할 때까지 목적지의 모집과 교환을 잠근다.|출발하면 증원군이 이동한다|16,17,04
증원군의 도착|필드 상태|주간 방어 전에 병력이 합류하는지 확인한다.|행군|증원군을 누르면 경로와 잔여 시간이 보인다. 이동 중에는 턴을 마칠 수 없다.|합류|12초 뒤 도착한 병력은 새 성의 주둔군이 된다. 출신과 단계는 유지한다.|다음 선택|방어할 영웅이 그 성에 있다면 직속 부대의 빈칸에 합류한다. 원정에 데려가려면 영웅이 직접 인솔한다.|도시에서 병력 교환 가능|04,10,17
야간 공성전 준비|턴 종료|오늘 밤 출전할 영웅과 부대를 확인한다.|목표 성 하나|오른쪽 위에 방어 목표를 두고 적 군단의 구성과 인원은 별도 줄에 표시한다.|출전 영웅|영웅을 선택하면 8칸이 보인다. 목표 성에 있으면 주둔군도 빈칸에 높은 단계부터 채운다.|확정|병력이 비었다면 패배 위험을 표시한다. 돌아가기를 누르면 현재 낮에 머문다.|출전을 확정하면 전장 배치로 이동|01,18
목표 성 방어전|전체 화면|적의 공격을 받는 성 하나를 지키면서 마법을 쓸 순간을 고른다.|부대 배치|공성전과 같은 방식으로 부대를 드래그한다. 배치를 확정하면 실시간 전투가 시작되고 경과 시간이 보인다.|하나의 전장|직속 부대와 합류한 주둔군이 참전한다. 연속 지형에서 스택별로 이동하고 교전한다. 발밑은 남은 인원, 머리 위는 체력이다.|아래쪽|지휘관, 최대 8개 아군 스택, 사용할 수 있는 마법 순서다. 주문을 조준할 때도 시간이 흐른다.|경영을 멈추고 이 전투 한 번으로 판정|19
방어전 결과|결과 화면|이번 웨이브가 끝나고 목표 성이 누구의 땅이 됐는지 확인한다.|한 번의 판정|전투 승패를 먼저 표시하고 그 아래 성의 소유 상태를 보여준다. 패배하면 목표 성이 함락된다.|병력 정산|전사와 귀환 인원을 표시한다. 이번 예시는 참전 25명 중 5명이 전사하고 20명이 귀환했다.|다음 날|함락되면 모집을 잃는다. 데려온 직속 병력은 남는다. 도시의 사상과 발전 단계는 유지되므로 이후 적이 같은 유닛을 생산할 수 있다.|세계 통일과 최후 방어를 모두 달성하면 엔딩|01,20
최종 승리와 패배|결과 화면|이번 원정의 결말을 보고 다시 도전한다.|승리|모든 도시를 보유하고 최후 공세까지 막으면 통일된 세계를 배경으로 승리 결과를 띄운다.|패배|패배한 경우 마지막으로 무너진 지점과 원인을 같은 자리에 보여준다. 마지막 성을 잃으면 패배한다.|반복 플레이|새 판과 타이틀만 둔다. 다음 판에는 플레이어의 지식이 남는다.|한 판 종료|21,01
타이틀과 새 게임|시작 화면|한 번의 선택으로 새 지도를 열고 시작한다.|배경|멀리서 본 성과 세계의 풍경을 크게 쓴다. 제목은 상단 중앙에 둔다.|가운데 아래|새 게임이 첫 동작이다. 설정과 종료는 보조 동작이다. 저장이 없는 규칙이므로 불러오기는 없다.|시작|맵을 생성하는 동안 같은 배경을 유지하다 본성으로 전환한다. 월드 생성 옵션은 따로 요구하지 않는다.|첫 화면은 본성을 중심으로 한 3D 필드|01,22
설정과 종료|시스템 창|조작과 소리를 조정하고 안전하게 게임을 끝낸다.|진입|타이틀 또는 오른쪽 상단 메뉴에서 연다. 낮은 턴 종료를 확정할 때까지 계속된다.|중앙|음량, 화면 크기, 카메라 감도 등 직접 조절할 항목만 배치한다. 조작키는 별도 펼침으로 둔다.|종료|진행 중인 판이 사라지는 동작은 한 번 더 확인한다. 닫으면 원래 선택과 카메라 위치로 돌아간다.|게임 도중 재시작은 확인 후 새 판으로 이동|01,21
도시 발전에서 완성된 건물 선택|도시 발전|지은 건물의 효과와 이 도시의 생산량을 확인한다.|상단|도시 인구와 턴당 인구 증가량, 골드 생산량이 한 줄에 보인다.|사슴성채|성에 처음부터 있던 건물은 기존 건물로 표시한다. 다시 지을 수 없다.|하단|선택한 건물의 효과를 표시한다. 비용과 건설 기간은 숨긴다.|다른 건물을 선택하면 상세가 바뀐다|07,05,08
방문 영웅의 마법 학습|두 대상의 창|이 도시에서 지금 레온이 배울 수 있는 마법은 무엇인가?|방문자 한 명|브랜포드와 레온 한 쌍만 연결한다. 다른 영웅의 초상이나 장비는 없다. 도시를 떠나면 학습 창이 닫힌다.|왼쪽 목록|이 도시가 가르치는 주문 중 지금 배울 수 있는 것을 먼저 놓는다. 습득한 주문과 공개된 조건이 남은 주문은 구분한다.|오른쪽 미리보기|선택한 주문의 효과와 비용만 보여준다. 배운 마법은 영웅의 마법 목록에 들어가고 중복 결제는 막는다.|학습 후 목록 갱신, 닫으면 같은 도시로 복귀|05,09,18
병력 모집|도시 하위 창|어떤 유닛을 몇 명 모집할까?|현재 유닛|상단에 이 성의 현재 인구가 보인다. 왼쪽에는 모집할 유닛이 보인다.|모집 한도|주민 100명을 남기고 한 명당 인구 1명과 6골드를 쓴다. 주민 120명과 162골드로 최대 20명을 모집한다.|수량 선택|막대를 끌거나 휠로 한 명씩 조절한다. 선택한 수량에 필요한 인구와 골드만 비용으로 표시한다.|모집 직후 주둔군 슬롯으로 복귀|27,05,28
건설 중인 도시|도시 상태|다시 모집할 수 있는 시점을 확인한다.|모집 제한|대수로가 완공될 때까지 이 도시에서 새 모집을 할 수 없다.|공사 진행|슬롯 위에 공사 중인 건물과 남은 턴을 표시한다. 인구와 골드는 아침에 늘어난다.|기존 병력|기존 주둔군을 방문 영웅에게 넘길 수 있다.|다른 도시에서는 계속 모집 가능|07,05,10
모집 직후 주둔군|도시 상태|새로 모집한 병력이 어디에 합류했는지 확인한다.|즉시 반영|왕실 기사 6명을 모집해 주둔군이 46명에서 52명으로 늘었다.|여덟 칸|빈칸을 지정하거나 기존의 같은 유닛과 합칠 수 있다. 방금 늘어난 칸을 잠깐 강조한다.|유닛 상세|배치된 슬롯을 우클릭하면 그 등급의 능력치를 볼 수 있다.|모집 아이콘으로 다시 수량 선택|28,06,05
최대 인원 선택|도시 하위 창|이 성에서 몇 명을 더 모집할 수 있을까?|한도 재계산|주민 114명과 126골드가 남아 최대 14명을 더 모집할 수 있다.|최대|막대 오른쪽 끝을 누르면 14명으로 맞춰진다. 슬라이더로 다시 줄일 수 있다.|확정|확정하면 주민 100명과 42골드가 남는다. 새로 모집한 전원이 즉시 합류한다.|닫으면 같은 성의 주둔군으로 복귀|27,05,25
영웅이 받을 수 있는 병력|필드 미리보기|영웅을 고른 뒤 아군 성 위에 포인터를 올려 받을 수 있는 병력을 살핀다.|이동 전|대상 위에 유닛과 최대 인원만 나타난다. 클릭하지 않아도 된다.|계산|성에 46명이 있고 영웅의 남은 지도력이 30이면 최대 30명을 받을 수 있다.|우클릭|성을 우클릭하면 영웅이 현재 방향에서 접근한다. 도착한 시점의 병력과 남은 지도력으로 다시 계산한다.|미리보기는 병력을 예약하지 않는다|02,10,05
병력 수량 선택|두 대상의 창|왕실 기사를 레온의 4번 칸으로 끌어놓고 원하는 만큼 배정한다.|수량 조절|비율 바에서 30명 중 12명을 선택한 상태다. 더하기와 빼기 또는 휠로 한 명씩 조절한다.|확정|12명을 배정하면 성에는 34명이 남는다. 레온의 4번 칸에는 12명이 생긴다.|취소|취소하거나 창 밖에 놓으면 양쪽 병력은 변하지 않는다. 실제 이동은 확정할 때 한 번만 일어난다.|나머지 15명은 다른 칸에도 배정 가능|10,02
영웅의 공성 준비|두 대상의 창|레온을 좌클릭하고 달샘을 우클릭하면 두 부대가 마주 보인다.|공격군|직속 부대 8칸과 동시 공격 인원을 본다. 한 칸에 최대 6명이 공격한다. 빈칸으로 끌어 인원을 나눌 수 있다.|수비대|오른쪽에는 목표 성과 그곳에 남아 있는 유닛을 등급별로 나눈다. 이동 중 수비대가 변할 수 있다.|공성 출발|병력이 있으면 출발한다. 성 둘레에 도착하면 부대 배치로 들어간다. 이동 중 다른 곳을 지정하면 취소한다.|도착 전까지 이동력 소모|32,02,14
영웅의 공성전|실시간 전투|영웅이 데려온 부대의 위치를 정하고 성의 수비대와 싸운다.|배치|전장 또는 아래 슬롯에서 부대를 끌어 배치한다. 시작 버튼을 누르기 전까지 양쪽 모두 대기한다.|자동 전투|각 칸이 한 부대로 싸운다. 영웅의 마법을 한 번 사용할 수 있다. 퇴각을 누른 후 3초 동안에도 피해를 입는다.|시간|공성 중에는 필드 이동과 생산, 다음 웨이브의 시계가 정지한다. 전투는 실시간으로 진행된다.|적 수비대가 사라지면 점령|33,31
공성 결과|결과 화면|성이 누구에게 남았는지와 영웅의 생존 인원을 확인한다.|점령|수비대를 전멸시키고 아군이 생존하면 그 성은 아군 소유가 된다. 첫 점령 때는 정규병 3명이 귀순한다.|패배|성의 소유권은 유지된다. 전투에서 살아남은 수비대만 성에 남는다.|복귀|지도로 돌아가거나 귀순 병력 편성으로 이어진다. 한도를 넘긴 인원은 새 성에 남는다.|같은 날로 복귀|02,05,10
시설 선택|필드 상태|시설 자체의 효과와 상태를 확인한다.|시설 좌클릭|제재소의 이름과 건설 비용 감소 효과, 확보 여부만 보여준다.|영웅이 선택됐을 때|아직 확보하지 않은 시설을 우클릭하면 선택한 영웅이 이동한다. 도착하면 효과가 적용된다.|확보한 뒤|효과는 유지되고 추가 파견은 없다. 시설은 영웅 목록이나 영웅별 명령을 만들지 않는다.|다른 시설에도 같은 규칙 적용|02,03,08
주점|도시 창|첫 점령 전에 두 번째 영웅을 고용할지 결정한다.|영웅 모집|아군 성 왼쪽의 투구 아이콘으로 주점을 연다. 방문 중인 영웅이 없어도 된다.|고용|공유 골드 60으로 세린을 고용하면 이 도시에 도착한다. 주둔군을 배정해 바로 출발할 수 있다.|첫 점령|아직 고용하지 않았다면 새로 점령한 성에서 무료로 합류한다. 한 영웅은 한 번만 합류한다.|고용한 영웅과 병력 교환 가능|05,10
영지 이주|필드 상태|해방한 밀밭에 브랜포드 주민을 보낼까?|수비대|영웅을 선택해 영지를 우클릭한다. 도착하면 교전과 이탈 중 하나를 고른다.|정착|가장 가까운 성을 보유해야 그 성에서 이주할 수 있다. 미발견 성의 이름은 숨긴다.|도시 편입|도시에 주민 100명을 남겨야 한다. 편입 후 가까운 도로에서 영지로 길이 갈라진다.|관할 도시만 효과 적용|02,11,05,37
도시 영지|도시 하위 창|같은 도시에 어느 영지를 더 편입할까?|도시별 합산|관할 영지의 효과만 합산한다. 성마다 가까운 곳 6개와 외곽 2개가 있다.|조합|왼쪽은 각 영지 한 곳의 효과, 오른쪽은 조합의 달성 조건과 추가 효과다.|함락|영지와 조합은 소속 도시에 남는다. 성을 되찾으면 보너스도 되찾는다.|성 병력 옆 영지 버튼으로 진입|05,36"""
items=[r.split('|') for r in raw.splitlines()]
assert len(items)==37
photos={}
galleries=[]
def add_gallery(folder,prefix,samples,name,title,desc):
 start=len(items)
 for record in samples.splitlines():
  key,*rest=record.split('|')
  rest[-1]=','.join(str(start+1+int(v[1:])) if v.startswith('+') else v for v in rest[-1].split(','))
  items.append(rest)
  photos[len(items)]=folder/f'{prefix}{key}.png'
  if not photos[len(items)].is_file(): raise FileNotFoundError(photos[len(items)])
 galleries.append((name,title,desc,range(start+1,len(items)+1)))
 return start

if captures:
 samples="""CampEncounter|독립 거점의 수비대|필드 교전|지금 붉은 쌍검병을 상대할 수 있을까?|거점의 주인|수비대와 이긴 뒤 모집할 유닛이 같다. 도전 전에 특성을 확인하고 이탈할 수 있다.|첫 원정|한 판에 근접 둘과 원거리 둘이 등장한다. 첫 거점은 시작 시야 안에 있다.|승리|영웅이 이기면 소유한 도시 전체에서 해당 유닛을 모집할 수 있다.|지도에서 영웅을 고르고 거점을 우클릭|02,11,39
CampRecruit|해방한 부대 모집|도시 창|이번 주 붉은 쌍검병 여섯 명을 어느 도시에서 뽑을까?|목록|해방한 부대만 도시의 모집 목록에 들어간다. 그림을 누르면 중앙의 비용과 수량 범위가 바뀐다.|공유 한도|도시마다 다른 주민 수와 모든 도시가 공유하는 골드, 유닛 종류별 주간 잔여 인원을 함께 확인한다.|편성|모집한 부대는 성에 남는다. 영웅이 방문하면 원하는 칸으로 옮겨 다음 원정에 데려간다.|다음 주 첫날에 여섯 명으로 회복|38,25,10,44
Discovery|탐험지의 두 보상|필드 선택|지금 적 성을 찾을까, 앞으로 더 많은 병력을 이끌까?|발견|영웅 혼자서도 탐험할 수 있다. 장소를 우클릭해 도착하면 두 선택지가 열린다.|결정|왼쪽은 즉시 쓸 수 있는 보상이다. 오른쪽은 선택한 영웅에게 귀속되는 장비다.|보류|창을 닫아 두고 다른 영웅으로 돌아와도 된다. 한 번 선택하면 어느 영웅도 다시 받을 수 없다.|영웅 한 명과 장소 한 곳|02,41,09
Treasures|영웅의 소지품|영웅 창|진군의 뿔나팔을 가진 장수는 몇 명을 더 데려갈 수 있을까?|소유자|영웅을 더블클릭하면 그 영웅의 병력과 장비, 마법이 열린다. 아래 설명은 선택한 소지품 하나에만 해당한다.|장비|뿔나팔을 얻으면 지도력이 3 오른다. 장화는 이동력, 주머니는 전리품, 뇌광석은 시전에 영향을 준다.|성물|영웅이 가지고 있는 동안에만 봉헌할 수 있다. 이 장면은 모든 장비를 넣은 검증용 예시다.|부대와 영웅 장비는 별도 소유|40,09,46
Districts|도시의 특화 건물|도시 발전|이 성의 주변 상황을 가장 잘 살릴 건물은 무엇일까?|시기|도시 2단계부터 건설할 수 있다. 특화 건물이 도시의 단계를 대신 올리지는 않는다.|도시별 선택|밀밭이 많으면 곡물 창고, 영지가 넓으면 교역소가 유리하다. 역참과 치유원은 원정을 지원한다.|지속|성마다 한 곳만 지을 수 있다. 성을 잃어도 완공한 건물은 그곳에 남는다.|일반 건물과 공사 일정을 공유|07,37,43
Riftblade|네 학파의 전용 유닛|도시 발전|고대 학파를 택하면 어떤 부대가 나올까?|미리보기|한 화면에 네 학파의 건물과 병종이 모두 보인다. 건물 한 칸을 고르면 아래에 상세가 표시된다.|결정|3단계 학파 건물을 착공할 때 학파가 정해진다. 장터와 이 건물을 모두 지어야 도시가 3단계에 도달한다.|보상|고대 학파는 도시 기본 유닛의 사거리를 늘린다. 추가로 적 후방에 나타나는 균열 검사를 모집한다.|미리보기와 건설을 분리|07,42,44,48
AcademyRecruit|한 도시에 모인 여섯 부대|병력 모집|기본 유닛, 학파 유닛과 독립 거점 부대를 어떻게 조합할까?|출신|왼쪽부터 도시 기본 유닛과 학파 유닛, 해방한 네 거점의 부대가 보인다. 아직 열리지 않은 선택지는 숨긴다.|비용|학파 유닛 한 명은 주민 한 명과 12골드다. 거점의 모집 인원을 쓰지 않는다.|배정|모집 후 병력은 성에 남는다. 주둔 중인 영웅에게 드래그해 나눠 줄 수 있다.|여섯 종을 해금한 검증용 도시|39,43,10,48
MoonTrial|성물 수호대|성소 교전|방패병이 사수를 지키는 월식의 정원에 어떻게 도전할까?|편성|달샘 성물은 철문 방패병, 마도사, 숲 장궁병이 지킨다. 부대별 이름과 수를 공개한다.|재도전|영웅이 패배해도 수호대가 입은 손실은 남는다. 이탈해 전력을 모아 다시 도전할 수 있다.|운반|승리한 영웅이 초승달의 눈물을 얻는다. 도시의 영웅 방문과 봉헌이 남는다.|성물은 한 영웅의 소지품|11,41,46
MoonOffering|성물을 들고 돌아온 영웅|도시 방문|이 영웅이 가진 성물로 이 도시의 마지막 건물을 열 수 있을까?|대상|영웅을 고르고 성을 우클릭한다. 영웅이 도착해야 가지고 온 성물을 봉헌할 수 있다.|짝|태양의 성배는 브랜포드, 초승달의 눈물은 달샘, 산의 심장은 돌마루에 봉헌한다.|다음 단계|봉헌하면 해당 성의 마지막 사상 건물을 지을 수 있다. 다른 건물과 비용 조건은 유지된다.|봉헌해도 다른 성물은 남는다|45,13,07
LastNight|최후 공세의 적 편성|야간 방어|잿빛 군주와 함께 어떤 유닛이 오는가?|조건|세 성을 차지한 다음 주간 방어전에서 최후 공세를 맞는다. 군주도 전체 공격 인원에 포함된다.|전력|위는 적 부대, 아래는 선택한 영웅이 보유한 부대다. 적 특수 부대에 포인터를 올려 특기를 확인한다.|결정|전투 전에 아군 부대를 드래그해 배치한다. 적이 뭉치면 투척병이, 군주를 상대로는 거인 사냥꾼이 유리하다.|직속 부대와 방어 지원군 출전|17,18,49
Rift|전투 중 균열 이동|실시간 교전|후열로 들어간 검사가 적의 첫 사격을 흐트러뜨릴 수 있을까?|발동|균열 검사가 시작 직후 가장 멀리 있는 적 곁으로 한 번 이동한다. 전투 전 배치 중에는 이동하지 않는다.|표시|떠난 자리와 도착한 자리에 청록색 잔상이 남는다. 착지 후에는 가까운 적부터 공격한다.|조건|효과를 비교하기 위해 네 학파 유닛을 한 군대에 모은 검증 화면이다. 일반 플레이에서는 한 도시당 한 학파만 선택한다.|학파 넷을 함께 놓은 전투 테스트|43,44,18
LastSlam|잿빛 군주의 내려찍기|실시간 교전|공격 예고 범위 안에 아군이 몇 부대나 있는가?|예고|공격 직전의 붉은 원이 실제 피해 반경이다. 부대 수가 많아도 원 밖에 있으면 내려찍기에 맞지 않는다.|대응|전투 전에 사수와 전열 사이에 간격을 둔다. 적의 공격을 지연하는 주문으로 시간을 벌 수 있다.|승패|모든 도시를 보유하고 최후 공세를 이기면 승리한다. 방어에 실패하면 목표 성을 잃는다.|군주가 있는 전투|47,18,19,20"""
 add_gallery(captures,'Realm',samples,'모집과 전투','필드에서 마주친 부대가 다음 원정의 아군이 된다','장면마다 다른 진행 상태와 시험용 편성을 사용했다. 장면을 누르면 전투 화면과 조건을 볼 수 있다.')
conquest_start=len(items)
if conquest:
 samples="""Opening|집결 도시를 고르다|1일 · 침공 예고|가까운 영지를 먼저 볼까, 달샘으로 바로 갈까?|첫 단서|집결 도시와 병종은 첫날부터 알려 준다. 적 병사를 눌러 어디서 어떻게 얻을지 살펴본다.|시야|아직 발견하지 못한 성은 직접 선택할 수 없다. 레온을 기준으로 방향과 예상 도착일만 확인한다.|출병|4일차까지 점령하면 출병을 막을 수 있다. 기다리면 성의 수비대가 줄어든다.|시드 310에서 레온이 본 첫 단서|+1,01
Unit|적의 능력을 탐내다|4일 · 적 유닛|저 주문을 아군으로 쓰려면 어디를 공격해야 할까?|출신|달샘에서 모집하는 2단계 달빛 술사다. 성을 처음 점령하면 바로 아군에 합류한다.|반경|달빛은 연속해서 쏘지 않는다. 원 안에 뭉친 부대를 함께 친다. 전열을 나누면 한 번에 맞는 부대가 줄어든다.|기회|오늘 성을 공격하면 14명, 출병을 기다렸다가 공격하면 11명이다.|지금 공성할지 하루 기다릴지 선택|+2,14,31
Split|병력 수와 공격 인원|5일 · 편성|같은 23명으로 한 번에 더 많이 공격할 수 있을까?|전열|한 칸에서 최대 6명이 공격한다. 나머지는 전열이 쓰러질 때 그 자리를 메운다.|나누기|첫 칸에서 빈 두 번째 칸으로 끌고 11명을 고른다. 한 번에 공격할 수 있는 인원이 6명에서 12명이 된다.|위험|더 나누면 첫 공격 인원이 늘어도 적의 범위 공격에 여러 칸이 함께 맞을 수 있다.|수량을 확정하기 전 변화 비교|+3,30
Siege|출병 직후의 공성|5일 · 달샘 성문|먼저 떠난 적이 돌아오기 전에 성을 빼앗을 수 있을까?|정찰|달샘을 지키던 14명 중 3명이 출병했다. 지금 남은 11명은 네 부대다.|편성|민병대 12명과 11명을 두 칸에 놓는다. 공성 버튼을 누르기 전에 적의 기술과 귀순할 인원을 볼 수 있다.|결정|출병 전에 잡으면 이번 주에 적 술사가 없다. 지금 잡으면 방어전에서 두 편이 같은 주문을 쓴다.|달빛 술사 3명을 얻는 전투|+4,31
Enemy|적의 첫 달빛|5일 · 낮 전투|주문이 완성되기 전에 술사에게 닿을까?|예고|달빛이 차오르는 동안 부대는 계속 이동한다. 주문이 떨어질 무렵의 위치가 중요하다.|대응|미리 전열을 벌리거나 레온의 위압을 사용해 상대의 다음 공격을 3초 늦춘다.|철수|낮에는 퇴각할 수 있다. 3초간 전투가 계속되어 적의 주문이 철수보다 빨리 완성될 수 있다.|같은 준비음을 다음 전투에서 다시 듣는다|+5,32
Reward|첫 점령과 귀순|5일 · 공성 승리|획득한 병사는 지금 어디에 있을까?|전사와 생존|민병대 23명 중 16명이 살아남았다. 7명은 전사했다. 귀순자는 전투 생존자와 구분해 표시한다.|귀순|달빛 술사 3명이 레온에게 합류한다. 칸이나 지도력이 부족했다면 남은 인원은 달샘에 남는다.|다음 행동|귀순 병력 편성으로 바로 이동한다. 한 번 잃었다가 되찾은 도시에서는 귀순자가 다시 나오지 않는다.|인솔 인원 16명에서 19명으로 증가|+6,+9,33
Organize|아군이 된 달빛 술사|5일 · 병력 교환|술사를 데리고 돌아갈까, 새 성에 남길까?|확인|달샘의 주둔군은 0명이다. 새로 얻은 세 명이 모두 레온의 세 번째 칸에 있다.|추가 모집|지도력은 네 명분이 남았다. 여유가 있으면 주민과 골드를 써서 술사를 더 모집할 수 있다.|귀환|이 장면에서는 추가 모집 없이 본성으로 돌아간다. 술사는 적일 때와 같은 방식으로 주문을 준비한다.|새 성과 영웅은 각각 8칸|+7,10
Both|같은 도시에서 갈린 두 편|7일 · 야간 방어|내 술사가 주문을 준비하는 동안 누가 앞을 지킬까?|위쪽|점령 전에 출발한 적 술사 세 명은 그대로 침공군에 남았다. 영토의 소유권이 바뀌어도 돌아가지 않는다.|아래쪽|민병대는 각각 9명과 7명이다. 새로 합류한 술사 3명까지 19명이 싸운다.|첫 배치|근접 병력이 술사를 향하면 근처 보병이 대신 붙잡는다. 내 보병과 술사가 달빛에 함께 맞지 않도록 간격을 살핀다.|적과 아군에 달빛 술사가 세 명씩 있다|+8,17
Impact|우리 편의 첫 달빛|7일 · 브랜포드 방어전|며칠 전 두려워하던 주문을 지금은 어떻게 살릴까?|동시 타격|보랏빛 궤적이 양방향으로 이어진다. 아군과 적군은 같은 주기와 판정을 사용한다.|결과|적 술사의 달빛은 앞줄 두 부대에 맞고, 내 술사는 적 술사를 맞힌다. 보병이 버티는 시간이 달빛 한 발의 차이를 만든다.|다음 원정|적의 대부대가 버틴다면 돌마루의 분쇄가 다음 목표다. 달샘을 잃으면 술사를 새로 모집할 수 없다.|귀순자의 활약은 결과에서 확인한다|+9,+5,01
Defended|같은 달빛이 성을 지키다|7일 · 방어 승리|이틀 전 나를 공격한 주문은 이제 누구를 지켰을까?|달샘 공성|5일 차에는 달샘의 적 술사가 우리 군에 한 번에 46 피해를 줬다.|브랜포드 방어|이번에는 귀순한 술사가 적에게 46 피해를 줬다. 두 기록은 한 번의 기술로 준 피해다.|생존|참전한 열아홉 명 중 열다섯 명이 돌아왔다. 이번 주의 손실을 확인하고 다음 원정을 계획한다.|첫 점령 결과와 이번 방어 결과를 비교한다|+5,+8,01"""
 add_gallery(conquest,'Conquest',samples,'도시와 정복','달샘에서 맞은 첫 주문을 이틀 뒤 내 손으로 쓴다','한 원정에서 적 술사를 처음 발견한 순간부터 귀순한 술사가 본성을 지키는 순간까지 따라간다.')
 galleries.insert(0,galleries.pop())
belfry_start=len(items)
if belfry:
 samples="""BelfryEnter|검은 종탑의 입구|중립 던전|이번 주 군주를 맞기 전에 어디까지 올라갈 수 있을까?|진입|지도에서 영웅을 선택하고 종탑에 접근한다. 첫 수비대와 교전하기 전에 내 부대를 살핀다.|연전|각 층의 적은 새로 등장한다. 내 병력은 바로 전 층에서 살아남은 병사만 다음 층에 배치한다.|중단|교전에서 지거나 퇴각하면 이번 도전에서 아직 받지 않은 보상이 사라진다. 다음 주 첫날 다시 시작한다.|1층부터 3층까지 한 번의 원정|+1,11
BelfryGamble|한 층 더 오를까|2층 승리|지금 100골드를 받는 것과 마지막 전투 중 어느 쪽이 나을까?|현재 보상|1층의 누적 보상은 40골드와 경험치 1이다. 두 번째 승리 후에는 100골드와 경험치 2가 된다.|선택|지금 보상을 받으면 이번 도전을 마친다. 더 올라가면 남은 병력으로 다시 배치한다.|위험|최상층에서 패배하면 2층까지의 미수령 보상도 잃는다. 이미 입은 병력 손실도 남는다.|층마다 보상을 받을지 새로 결정한다|+2,+0
BelfryPrize|종탑에서 돌아오다|3층 승리|위험을 감수하고 세 번째 승리로 무엇을 얻었을까?|정산|최상층의 누적 보상은 180골드와 경험치 3이다. 각 층의 누적 금액을 모두 더해 받지 않는다.|전리품|전투를 마친 영웅이 메아리 종을 얻는다. 지휘 기술을 처음 쓴 뒤 5초가 지나면 한 번 더 쓸 수 있다.|귀환|병사 수를 확인하고 다음 공성에 나설지, 본성으로 돌아가 수비할지 결정한다.|골드와 경험치에 메아리 종을 더한다|+3,+1
EchoBell|메아리 종|영웅 소지품|위압을 언제 써야 두 번째 효과까지 살릴 수 있을까?|시작|메아리 종을 가진 영웅이 지휘 기술을 처음 사용한다. 다음 시전까지 기다릴 시간은 5초다.|반복|전장이 열려 있으면 다시 활성화된 기술을 원하는 순간에 누른다. 세 번째 시전은 없다.|구분|메아리 종은 지휘 기술에 적용된다. 달빛 술사의 공격이나 석갑병의 분쇄를 복제하지 않는다.|전투가 끝나면 다음 전투로 이월되지 않는다|18,+0"""
 add_gallery(belfry,'Realm',samples,'검은 종탑','마지막 층에 도전할까, 전리품을 챙겨 돌아갈까','한 번의 원정에서 남은 병력과 아직 받지 않은 보상을 함께 비교한다.')
assert all(len(r)==11 for r in items)
wild_start=len(items)
if args.wilds:
 samples="""WildGuard|밀밭의 가시멧돼지|영지 정찰|밀밭을 빼앗으려면 어떤 부대를 보낼까?|선택|밀밭을 한 번 눌러 수비대의 모습과 수를 확인한다.|판단|가시멧돼지는 근접 공격을 되돌려 준다. 궁수를 데려오면 피해를 줄일 수 있다.|이주 비용|주민 5명을 보낼 여유가 있는지도 미리 확인한다.|밀밭을 지키는 네 마리와 맞선다|+1,02
WildEncounter|밀밭을 지키는 적|현장 교전|지금 공격할까, 원거리 부대를 더 데려올까?|대상|레온을 선택해 밀밭을 우클릭하고 이동한다.|대치|왼쪽에는 도착한 영웅과 병력, 오른쪽에는 수비대와 특기가 보인다.|교전|싸우기로 했다면 배치 화면에서 부대를 옮기고 전투를 시작한다.|승리해야 주민을 보낼 수 있다|+2,+0
Habitat|해방한 밀밭|이주|당장 주민을 보낼지 병력 모집에 남길지 정한다.|수비대 격퇴|영웅이 이긴 뒤에도 아직 이곳의 효과는 발생하지 않는다.|이주|관할 성에서 주민 5명을 보내면 도로가 생기고 인구 증가량이 오른다.|새 병력|이제 브랜포드에서 매주 가시멧돼지 세 마리를 모집한다.|도시의 모집 목록이 바뀐다|+3,37
HabitatRoad|밀밭에서 바로 모집|첫날 · 영지 편입|지금 해방한 밀밭에서 누구를 데려올 수 있을까?|관할|오른쪽에 이주민을 보낸 브랜포드와 이주 인구가 표시된다. 길이 기존 도로와 이어진다.|선택|모집을 누르면 영지를 소유한 성이 열리고 가시멧돼지가 선택된다.|배치|여기서 모집한 유닛은 성에서 대기한다. 원정 중인 영웅에게 자동으로 보내지 않는다.|성에 들어가 같은 동물을 찾는 과정을 건너뛴다|+4,+2
Tame|첫 가시멧돼지 모집|첫날 · 병력 모집|이 밀밭 덕분에 내 성에서 무엇을 모집할 수 있을까?|출신|밀밭을 지키던 가시멧돼지가 브랜포드의 민병대 옆에 나타난다.|비용|한 마리에 주민 1명과 9골드가 든다. 이번 주 세 마리 중 하나를 모집한다.|단계|모집할 때의 도시 단계가 적용된다. 첫날 브랜포드는 1단계다.|병력 창의 빈칸에 곧바로 들어간다|+5,+3
TameGarrison|성에 합류한 멧돼지|첫날 · 주둔군|성에서 전열을 맡길까, 영웅과 원정에 보낼까?|편성|레온이 민병대 18명을 데려간 뒤 성에 남은 다섯 명 옆에 가시멧돼지 한 마리가 자리를 잡았다.|교환|레온이 돌아오면 병력 교환 창에서 가시멧돼지를 영웅의 빈칸으로 끌어다 놓을 수 있다.|주간 수량|주둔군을 원정에 보내도 모집분은 늘지 않는다. 다음 주가 시작되면 다시 세 마리가 된다.|영웅과 주둔군은 따로 관리한다|+6,10,+4
HabitatOffers|남은 두 마리|첫날 · 도시 영지|어느 영지에서 어떤 유닛을 더 데려올 수 있을까?|이번 주 모집|편입한 영지에서 기르는 동물만 표시한다. 같은 동물을 기르는 곳이 여럿이면 수를 더한다.|왼쪽 클릭|해당 동물을 선택한 상태로 모집창이 열린다. 창을 닫으면 영지 목록으로 돌아온다.|오른쪽 클릭|그림을 우클릭하면 영지 목록을 떠나지 않고 유닛의 전투 특기를 확인한다.|주간 한도를 모두 쓰면 다음 주로 표시한다|+4,+7,+0
WildRoster|열 가지 모집 후보|목록 확인|다른 도시의 영지까지 내 목록에 나타나지는 않을까?|표시 조건|독립 거점은 여러 도시가 공유하고 야생 유닛은 편입한 성에서만 공급한다.|배치|여섯 종류까지 한 줄, 일곱 종류부터 두 줄에 배치한다. 주문 전에 특기와 비용을 확인한다.|검증용 구성|한 성에 모든 종류의 서식 영지를 연결한 검사 장면이다. 실제 배치는 지도의 영지 분포에 따른다.|한 영지에서 공급하는 수는 매주 세 마리다|+8,+4
BeastDraft|야생 부대 배치|방어 준비|네 종류를 한 전선에서 운용한다면 어디에 놓을까?|전열|수정 골렘은 체력이 절반을 넘는 동안 원거리 공격에 강하고 가시멧돼지는 근접 피해를 반사한다.|후열|벼락매의 두 번째 표적이 생기는지 살핀다. 안개사슴이 빠져나갈 공간을 남긴다.|검증용 구성|각각 세 마리씩 편성한 별도 전투다. 배치가 끝날 때까지 시간이 흐르지 않는다.|배치 완료 후 전투가 시작된다|+9,+7
BeastBattle|벼락매의 두 번째 표적|실시간 전투|왜 두 부대가 한 번에 맞았을까?|첫 타격|첫 표적과 벼락매를 잇는 번개를 따라간다.|연쇄|표적에서 190 이내에 다른 적이 있으면 가장 가까운 한 부대에 번개가 튄다. 두 번째 피해는 절반이다.|대응|적의 벼락매와 싸운다면 두 부대가 함께 맞지 않도록 간격을 넓힌다.|이전에 만난 적의 특기를 아군이 쓴다|+8,+0"""
 add_gallery(args.wilds,'Realm',samples,'서식 영지','밀밭의 적이 브랜포드의 전열에 선다','첫날 민병대 18명이 밀밭에 출발한다. 마지막 세 장면은 모든 모집 후보와 전투 특기를 보려고 편성을 바꿨다.')

page_count=len(items)+12+len(galleries)


def new(key,title):
 c.bookmarkPage(key);c.addOutlineEntry(title,key,level=0)
 c.saveState();c.translate(0,H);box(0,0,W,H,bg)
 c.setLineJoin(1);c.setLineCap(1)
def end():c.restoreState();c.showPage()
def link(key,x,y,w,h):c.linkRect('',key,(x,H-y-h,x+w,H-y),relative=0,thickness=0)
def head(ch,title,sub):
 txt(41,36,'ENTIRE WORLD',17,teal,'l','g')
 txt(215,36,'/    '+ch,15,gray,'l','b')
 txt(1338,36,'화면 설계 초안 16',16,slate,'r','b')
 ln(42,62,1338,62,slate,1.2)
 txt(41,111,title,36,ink,'l','b',1280-154*len(galleries) if ch=='PLAYTEST' else 0)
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
 txt(665,813,'모집 예시',16,teal,'l','b');link('queues',655,790,95,44)
 if photos:
  txt(1144,813,'새 콘텐츠',16,teal,'l','b');link('changes',1131,790,104,44)
 txt(1338,813,'%02d  /  %02d'%(number+5,page_count),16,slate,'r','g')
def screen(i,x,y,scale=1):
 c.saveState();c.translate(x,-y);c.scale(scale,scale)
 q=c.beginPath();q.rect(0,-562.5,1000,562.5);c.clipPath(q,stroke=0)
 if i in photos:c.drawImage(str(photos[i]),0,-562.5,width=1000,height=562.5)
 else:draw(i)
 c.restoreState();box(x,y,scale*1000,scale*562.5,None,slate,0,1.3)
def leftmouse(x,y,right=False):
 box(x-15,y-21,30,42,wh,ink,12,1.8)
 box(x+1 if right else x-13,y-18,12,16,gold if right else teal,None,4)
 ln(x,y-20,x,y-1,ink,1.1);ln(x-14,y,x+14,y,ink,1.1)
def mapfoot(no):
 ln(42,780,1338,780,soft)
 for j,(key,title) in enumerate([('pairs','01  필드'),('same','02  대상 비교'),('visit','03  접근과 전투'),('economap','04  도시와 부대'),('warmap','05  전선과 진행'),('home','전체 화면 목록')]):
  x=42+(182 if photos else 200)*j
  if no==j+1:box(x-6,791,173,39,mint,None,6)
  txt(x+7,811,title,17,teal,'l','b');link(key,x-6,789,179,46)
 if photos:
  txt(1154,811,'새 콘텐츠',16,teal,'l','b');link('changes',1143,789,97,46)
 txt(1338,811,'%02d / %02d'%(no,page_count),16,slate,'r','g')
 end()
def gotoscene(i,x,y,w,h):link('s'+str(i),x,y,w,h)
matrix=[
 ('영웅','02',[('이동',2),None,('방문',10),('공성 준비',31),('확보',34),('교전',11),('지휘 배정',17)]),
 ('아군 성','04',[None,None,('도시 / 증원',15),('수비대 조회',14),None,None,None]),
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
txt(42,752,'같은 성은 도시를 열고 다른 아군 성에는 증원한다.  전선은 편성 화면에서 지정한다.  안개 속 객체는 대상에서 제외한다.',16,slate)
mapfoot(1)
new('same','02   같은 대상, 다른 선택')
head('TARGET','같은 달샘을 눌러도 첫 선택이 결과를 바꾼다','선택한 대상은 청록색으로 유지한다. 오른쪽 클릭으로 목표를 지정해도 명령을 내리는 쪽은 바뀌지 않는다.')
for j,(title,src,idx,action,desc) in enumerate([
 ('성만 선택','달샘',14,'수비대 정찰','달샘이 생산하는 유닛과 현재 수비대를 본다. 병력은 움직이지 않는다.'),
 ('영웅에서 적 성으로','레온',31,'직속 부대로 공성','레온에게 배정한 부대만 출전한다. 출발을 확정하면 이동하고 도착 후 부대를 배치한다.'),
 ('아군 성에서 점령한 성으로','브랜포드',15,'주둔군으로 증원','점령한 달샘에 병력을 보낸다. 출발과 도착 전후에 두 성에 남는 인원을 확인한다.')]):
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
 ('적 성','우클릭으로 전력을 비교하고 출발한다. 전투 동안 낮이 끝나지 않는다.',[(31,'공성 준비'),(32,'실시간 전투'),(33,'점령 또는 패배')])]):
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
 ('아군 성','같은 성','성 안으로 들어간다. 방문자가 없어도 된다.',[(4,'도시 선택'),(5,'도시 전경'),(7,'도시 발전')]),
 ('도시 유닛','—','현재 등급을 확인하고 모집할 수를 정한다.',[(6,'유닛 상세'),(25,'모집'),(27,'모집 직후')]),
 ('도시 주둔군','—','합류한 병력과 남은 모집 한도를 확인한다.',[(27,'주둔군'),(28,'최대 인원')]),
 ('아군 성','건물','선행 건물과 비용을 확인한다. 공사 중에는 모집할 수 없다.',[(7,'도시 발전'),(23,'기존 건물'),(26,'건설 중')]),
 ('주둔군 유닛','영웅 부대 칸','빈칸이나 같은 유닛에 배정한다. 드래그로도 가능하다.',[(10,'병력 교체'),(30,'수량 선택')]),
 ('직속 부대 칸','방문한 성의 병력','되돌릴 수를 정한다. 확정 전에는 원본이 유지된다.',[(10,'병력 교체'),(30,'수량 선택')]),
 ('방문 영웅','도시의 마법','도착한 한 명에게만 학습 비용과 효과를 보여준다.',[(24,'마법 학습'),(9,'영웅 상세')]),
 ('성물','해당 성','성물을 지닌 영웅이 도착해야 봉헌할 수 있다.',[(13,'성물 봉헌'),(7,'전설 건물')])]
warrows=[
 ('영웅','미확보 시설','도착하면 효과를 얻는다. 이미 확보한 시설은 조회만 한다.',[(3,'발견'),(34,'시설 상태'),(8,'금고')]),
 ('영웅','중립 몬스터','도착해서 교전 여부를 정한다. 승리하면 전리품을 얻는다.',[(11,'조우'),(12,'전리품'),(9,'장비')]),
 ('아군 성','다른 아군 성','12초 후 증원한다. 적 성은 영웅이 직접 공격한다.',[(15,'증원 편성'),(16,'행군')]),
 ('영웅','적 성','영웅의 병력만 싸운다. 생존자는 출전한 칸으로 돌아온다.',[(31,'공성 준비'),(32,'공성전'),(33,'결과')]),
 ('성 병력','영웅 부대','방어에 쓸 병력을 방문한 영웅에게 준다.',[(10,'병력 교환'),(17,'출전 확인')]),
 ('영웅','방어 전선','지휘관 한 명을 배정한다. 전투 중에는 마법을 사용한다.',[(17,'지휘 배정'),(18,'방어전'),(19,'결과')]),
 ('전투 결과','—','공성은 같은 날로, 웨이브 방어는 다음 날로 간다.',[(33,'공성 결과'),(19,'방어 결과'),(20,'엔딩')]),
 ('게임 메뉴','—','새 게임, 설정과 종료는 플레이 대상 지정에서 분리한다.',[(21,'타이틀'),(22,'설정'),(1,'탐험 시작')])]
routes('economap',4,'도시 안에서 병력과 자원을 다루는 방법','다른 객체가 필요한 명령과 단독으로 열리는 화면을 구분한다. 병력 사진을 직접 끌어서 대상 칸에 놓아도 같은 수량 창이 열린다.',cityrows)
routes('warmap',5,'탐험과 전투는 어디로 이어지는가','거점에는 거점의 정보만 남긴다. 영웅을 먼저 선택한 경우에만 그 영웅과 목표 사이의 행동이 생긴다.',warrows)
new('home','화면 목록')
head('SCREEN INDEX','어디에서 어떤 결정을 내리는가','플레이 중 중심이 되는 화면은 네 곳이다. 선택과 상호작용은 해당 장면에서만 나타난다.')
for k,(title,ids) in enumerate([('필드와 탐험',[1,2,3,34,9,11,12,36,37]),('도시와 성장',[4,5,23,6,7,25,27,28,26,35]),('점령과 방어',[14,31,32,33,15,16,17,18,19]),('방문과 기타 화면',[29,10,30,24,13,8,20,21,22])]):
 x=42+k*329
 txt(x,237,title,24,teal,'l','b');ln(x,266,x+298,266,teal,2)
 for j,i in enumerate(ids):
  y=294+j*43
  if i in [1,5,17,18]:box(x,y-21,299,42,mint,None,4)
  txt(x+10,y,'%02d'%i,17,teal,'l','g')
  txt(x+54,y,items[i-1][0],18,ink,'l','b' if i in [1,5,17,18] else 'r',241)
  ln(x,y+23,x+298,y+23,soft)
  link('s'+str(i),x,y-22,300,44)
txt(42,736,'숫자나 제목을 누르면 해당 장면이 열린다. 초록색은 주요 플레이 화면이다.',17,slate)
if photos:
 b(984,711,354,'새 콘텐츠와 실제 게임 화면',True,48);link('changes',984,711,354,48)
else:txt(1335,736,'그림은 게임 화면, 오른쪽은 설계 메모다.',17,teal,'r','b')
foot(1);end()
new('flow','게임 진행과 화면 흐름')
head('PLAYER FLOW','탐험과 경영은 한 필드에서 동시에 진행된다','플레이어가 시점을 옮기고 도시를 살피는 동안에도 명령을 받은 영웅은 이동한다. 병력은 도시별로 주문한 만큼만 나온다.')
for k,i in enumerate([1,5,17,18]):
 x=43+329*k
 screen(i,x,234,.307)
 txt(x+3,442,'%02d'%i,19,teal,'l','g')
 txt(x+46,442,items[i-1][0],22,ink,'l','b')
 link('s'+str(i),x,231,308,235)
 wrap(x+3,490,['영웅을 직접 움직여 안개를 걷는다. 아군 도시를 열거나 적 도시를 정찰한다.','도시마다 모집 수량을 정한다. 확정한 병력이 즉시 주둔군에 합류한다.','출전할 영웅을 고르고 그 영웅의 부대를 확인한다.','웨이브마다 목표 성 한 곳에서 한 번 싸운다. 지휘관의 마법으로 전투에 개입한다.'][k],296)
for i in range(3):arrow(353+329*i,322,368+329*i,322,teal)
box(43,614,1293,132,ink,None,7)
txt(75,652,'낮',18,sand,'l','b');txt(287,652,'필드  ↔  도시  ↔  야간 방어',21,wh,'l','b')
txt(75,704,'전투 후 복귀',18,sand,'l','b');txt(287,704,'방어전  →  전사·귀환·함락 판정  →  달라진 필드 또는 결말',21,wh,'l','b')
txt(1304,651,'한 판의 첫 장면은 본성 1곳과 영웅 1명',17,mint,'r')
txt(1304,705,'필드 외 장면은 중반 예시이며 수치는 임시값이다.',17,mint,'r')
foot(2);end()
new('rules','정보 공개와 도시 소유권')
head('VISIBILITY','달샘은 언제 내 도시 목록에 처음 나타나는가','정찰은 적을 볼 수 있게 하고, 점령은 그 도시의 병력을 지휘할 수 있게 한다.')
for k,(state,own,t,desc) in enumerate([('미발견',0,'안개 속','집결지 이름과 방향만 예고 가능'),('정찰 완료',0,'적 도시','선택한 적 성에서만 수비대 확인'),('점령 완료',1,'아군 도시','주둔군과 달빛 술사 배정 가능'),('재함락',0,'다시 적 도시','도시 등급과 데려온 병력 유지')]):
 x=42+k*329
 txt(x,226,'%02d'%(k+1),17,gray,'l','g');txt(x+40,226,state,22,ink,'l','b')
 box(x,264,305,151,fog if not k else soft,None,5)
 if k:castle(x+151,374,.84,not own)
 else:
  for j in range(7):circ(x+49+j*34,330+(-1)**j*13,31,'#97A7A6')
 cap(x+151,390,128,t,teal if own else red if k else slate)
 txt(x,449,desc,16,slate,'l','b',305)
 txt(x,502,'보유 도시',17,ink,'l','b');ln(x,524,x+303,524,slate)
 for j,name in enumerate(['브랜포드','돌마루']+(['달샘'] if own else [])):
  y=553+49*j
  if j==2:box(x,y-22,305,45,mint)
  txt(x+12,y,name,17,ink,'l','b');txt(x+285,y,['왕실 기사','석갑병','달빛 술사'][j],16,teal,'r','b');ln(x,y+24,x+303,y+24,soft)
txt(42,734,'시설은 발견 후 필드에, 확보 후 금고에 표시한다. 영웅을 고르고 아군 성 위에 마우스를 올리면 받을 병력이 보인다. 병력은 도착 후에만 옮긴다.',18,teal,'l','b')
foot(3);end()
new('city','도시 내부의 화면 구조')
head('CITY','왼쪽은 도시 메뉴, 아래쪽은 성 병력','남은 공간은 도시 전경으로 채운다. 왼쪽 아이콘에 마우스를 올리면 해당 기능의 이름만 표시한다.')
for j,k in enumerate([0,5]):
 x=42+j*660
 txt(x,217,['원격으로 열기','레온이 방문 중'][j],21,teal,'l','b')
 screen(k,x,245,.635);link_city(x,245,.635,bool(j))
 for a,(id,label) in enumerate(city_actions[3:] if j else city_actions[:3]):
  X=x+a*(210 if j else 158);city_icon(X+27,656,id,.72)
  txt(X+61,656,label,17,ink,'l','b');link('s'+str(id),X,627,152,59)
 txt(x,717,['도시 기능 세 개는 항상 같은 순서로 보인다.','초상 아래쪽은 방문자 전용이다. 성배는 봉헌할 수 있을 때만 보인다.'][j],17,slate)
foot(4);end()
new('wave','한 웨이브의 화면 흐름')
head('WAVE','7일마다 하나의 성을 지킨다','집결지를 누르면 침공 예고가 열린다. 4일째 목표와 인원이 공개되고 5일째 출병한다. 아래 예시의 목표는 브랜포드다.')
for k,id in enumerate([4,17,18,19]):
 x=42+k*329
 txt(x,222,['남은 턴','출전 확인','실시간 방어전','수비 결과'][k],21,teal,'l','b')
 screen(id,x,254,.309);link('s'+str(id),x,200,310,228)
 wrap(x,467,['현재 턴을 포함한다. 1턴이 남으면 턴 종료를 눌러 방어 준비로 넘어간다.','레온의 직속 부대 18명에 목표 성 주둔군 7명이 합류한다.','모든 병력이 한 전장에 모인다. 8초가 지난 현재 아군 20명, 적군 19명이 남았다.','브랜포드를 지켰다. 참전한 25명 중 5명이 전사하고 20명이 돌아간다.'][k],295)
box(42,609,1296,138,ink,None,7)
target(90,678,18);txt(134,677,'브랜포드',23,wh,'l','b')
for k,(t,v) in enumerate([('참전','25명'),('전사','5명'),('귀환','20명'),('도시 소유권','유지')]):
 x=456+k*231;ln(x-116,635,x-116,719,slate)
 txt(x,650,t,17,mint,'m','b');txt(x,696,v,25,sand,'m','b')
foot(5);end()
new('economy','도시 경영과 병력 모집')
head('CITY ECONOMY','왕실 기사 6명을 모집하고 대수로를 짓는다면','확정한 순간 주민 6명과 36골드를 쓰고, 여섯 명 전원이 주둔군에 합류한다.')
for j,(id,n) in enumerate([(25,'6명 선택'),(27,'6명 합류'),(26,'대수로 건설'),(7,'완공 후 모집 가능')]):
 x=42+329*j
 txt(x,212,['확정 전','즉시','다음 날','이틀 후'][j],16,teal,'l','b');txt(x+90,212,n,18,ink,'l','b')
 if j<3:screen(id,x,241,.308)
 else:
  box(x,241,308,173,ink,None,5)
  txt(x+22,269,'대수로 완공',16,sand,'l','b')
  txt(x+22,310,'인구   +6   →   +12명 / 턴',18,wh,'l','b')
  ln(x+22,335,x+285,335,slate)
  txt(x+22,374,'주둔군   52명 유지',20,mint,'l','b')
 link('s'+str(id),x,193,309,224)
box(42,445,1296,209,wh,soft,7)
for j,(t,a,b1,c1,d1,e1) in enumerate([('경과','모집 직전','모집 직후','다음 날','이틀 후','사흘 후'),('주민 수','120','114','120','132','144'),('인구 한도','20','14','20','32','44'),('성 병력','46','52','52','52','52')]):
 y=475+j*49
 for k,v in enumerate([t,a,b1,c1,d1,e1]):
  x=150+212*k
  if j==0:txt(x,y,v,17,slate,'m','b')
  elif k==0:txt(x,y,v,18,ink,'m','b')
  else:txt(x,y,v,22,teal if j==3 else red if k==2 and j==1 else ink,'m','g')
 if j<3:ln(68,y+23,1310,y+23,soft)
txt(43,693,'먼저 모집하면',18,teal,'l','b');txt(238,693,'6명 모두 즉시 전투에 투입할 수 있다. 주민 수가 감소한 만큼 골드 수입이 줄어든다.',18,ink)
txt(43,735,'착공하면',18,teal,'l','b');txt(238,735,'공사 중에는 브랜포드에서 모집할 수 없다. 착공한 날을 포함해 2턴이므로 다음 날 완공된다.',18,ink)
foot(6);end()
for i,row in enumerate(items,1):
 name,kind,question,*rest=row
 new('s'+str(i),f'{i:02d}   '+name)
 head(f'{i:02d}    /    '+kind+('    /    검토 제안' if i in (11,12,19,22) else ''),name,question)
 screen(i,42,196)
 if i==2:link('s29',42+358,196+142,124,159)
 if i==29:
  link('s10',42+355,196+128,140,166)
 if i==10:link('s30',42+147,196+209,76,86);link('s30',42+415,196+402,80,94)
 if i==31:link('s32',42+348,196+412,304,53)
 if i==35:link('s5',42+438,196+351,290,51)
 if i==33:link('s2',42+232,196+407,246,49);link('s10',42+499,196+407,269,49)
 if i==30:link('s10',42+235,196+364,163,48);link('s2',42+412,196+364,353,48)
 if i==5:link_city(42,196,1,True)
 if i in (6,7,13,23,24,25,28):link('s4',42+947,196+15,38,40)
 if i==4:link('s5',42+851,196+472,109,39);link('s17',42+580,196+15,142,40)
 if i==23:link('s5',42+947,196+80,38,40);link('s7',42+825,196+181,144,60)
 if i==7:link('s23',42+24,196+230,144,60);link('s26',42+724,196+445,219,56);link('s13',42+825,196+279,144,60);link('s5',42+947,196+80,38,40)
 if i==25:link('s5',42+827,196+121,45,45);link('s27',42+465,196+373,362,51)
 if i==26:link_city(42,196,1,True,True)
 if i==27:link_city(42,196,1,True,False,True)
 if i==28:link('s27',42+827,196+121,45,45)
 if i==17:link('s18',42+518,196+457,358,53)
 if i==1:link('s17',42+580,196+15,142,40)
 if i in [24,10,6,13]:
  x,y={24:(894,117),10:(867,110),6:(787,167),13:(782,138)}[i]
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
 foot(i+6);txt(776,813,rest[-2],16,slate,'l','b',344 if photos else 472)
 end()
new('queues','도시별 모집 한도')
head('RECRUITMENT','같은 골드를 두 도시가 나눠 쓴다','브랜포드에서 6명을 모집하고 나면 남은 골드로 다른 도시에서 몇 명을 더 모집할 수 있을까?')
for j,k in enumerate([25,28]):
 x=42+j*660
 txt(x,221,['브랜포드에서 6명 모집','브랜포드의 남은 한도'][j],20,teal,'l','b')
 screen(k,x,250,.635);link('s'+str(k),x,250,635,357)
box(42,640,1296,114,ink,None,6)
txt(74,677,'브랜포드',20,sand,'l','b');txt(260,677,'주민 114명 중 14명을 더 모집할 수 있다. 공유 골드는 126골드다.',19,wh)
txt(74,719,'돌마루',20,sand,'l','b');txt(260,719,'돌마루에 주민 130명이 있다면 인구 한도는 30명이다. 남은 골드로는 최대 21명을 모집할 수 있다.',19,wh)
foot(len(items)+7);end()
for page,(name,title,desc,scenes) in enumerate(galleries):
 key='changes' if page==0 else 'gallery'+str(page)
 new(key,name)
 head('PLAYTEST',title,desc)
 for j,(label,*_) in enumerate(galleries):
  x=1338-154*(len(galleries)-j)+8
  b(x,86,146,label,j==page,45)
  link('changes' if j==0 else 'gallery'+str(j),x,86,146,45)
 cols=2 if len(scenes)<=4 else 3
 rows=(len(scenes)+cols-1)//cols
 pitch=1317/cols
 step=552/rows
 for k,i in enumerate(scenes):
  x=42+pitch*(k%cols);y=209+step*(k//cols)
  w=pitch-21;h=step-18
  thumb=min(w*.59,(h-12)*16/9)
  draw_h=thumb*9/16
  box(x,y,w,h,wh,soft,7)
  c.drawImage(str(photos[i]),x+9,-y-(h+draw_h)/2,width=thumb,height=draw_h)
  tx=x+thumb+25
  txt(tx,y+h/2-32,f'{i:02d}',18,teal,'l','g')
  txt(tx,y+h/2,items[i-1][0],19,ink,'l','b',w-thumb-34)
  txt(tx,y+h/2+30,items[i-1][1],16,slate,'l','r',w-thumb-34)
  link('s'+str(i),x,y,w,h)
 foot(len(items)+8+page);end()
c.save()
import pypdf
doc=pypdf.PdfReader(P/'Entire-World-Wireframes.pdf')
assert len(doc.pages)==page_count
page_ids={p.indirect_reference.idnum for p in doc.pages}
for p in doc.pages:
 for a in p.get('/Annots',[]):
  dest=a.get_object()['/Dest']
  assert dest[0].idnum in page_ids, dest
print(len(doc.pages), 'pages',sum(len(q.get('/Annots',[])) for q in doc.pages),'links')
for i,r in enumerate(items):
 assert r[0] in doc.pages[i+11].extract_text(),r[0]
md=['# Entire World 화면 설계 초안 16','', '플레이 중에는 필드, 도시, 야간 방어, 방어전의 네 화면이 중심이다. 아래 번호는 개발 순서나 별도 창의 수가 아니라 장면 식별자다. 수치와 UI는 검토용이다.','', '## 화면 목록','', '| 번호 | 장면 | 형태 | 플레이어가 내릴 판단 |','|---|---|---|---|']
md[4:4]=['## 도시 내부','','- 필드에서 소유한 도시를 열면 전경과 주둔군이 먼저 보인다. 왼쪽 열의 원형 아이콘을 위에서부터 도시 발전, 병력 모집, 영웅 모집 순으로 배치한다. 이름은 마우스를 올렸을 때만 표시한다. 유닛 상세는 슬롯 우클릭으로 연다.','- 첫 화면에서 가장 큰 숫자는 현재 이 성에 있는 주둔군이다. 병력 모집을 누른 다음에만 모집 가능 인원과 비용을 보여준다. 모집 직후 해당 등급의 슬롯이 강조된다.','- 성 병력과 영웅은 각각 여덟 칸이다. 같은 출신과 등급은 합치고 다른 부대는 맞바꾼다.','- 왼쪽 열에서 방문 영웅의 초상 아래쪽에 병력 교체와 마법 학습을 추가한다. 봉헌 조건이 충족되면 그 아래에 성배가 나타난다. 떠나면 방문 전용 기능은 사라지고 도시 아이콘 세 개만 왼쪽에 남는다.','- 성벽과 독립적인 유닛 강화는 제외한다. 도시의 사상과 단계에 따라 생산 유닛이 달라진다. 아래 이름과 비용, 수치, 조건은 검토용 예시다.','','| 브랜포드 | I | II | III | IV | V |','|---|---|---|---|---|---|','| 마법 | 민병대 | 경비병 | 룬 검사 | 마검사 | 별빛 수호자 |','| 신앙 | 민병대 | 경비병 | 근위대 | 왕실 기사 | 태양 성기사 |','| 주술 | 민병대 | 경비병 | 영매 | 혼령 기사 | 혼백의 인도자 |','| 고대 | 민병대 | 경비병 | 기공병 | 기관 기사 | 천공의 파수꾼 |','','## 웨이브 진행','','- 웨이브마다 보유 도시 한 곳이 공격 목표가 된다. 집결 부대는 주초, 목표와 인원은 4일째 공개한다. 5일째 아침에 떠난 병력은 이후 점령해도 적이다.','- 선택한 영웅이 방어 목표에 있으면 주둔군이 빈칸에 합류한다. 낮 공성 후에는 같은 날로 돌아온다.','- 브랜포드를 지키러 레온의 직속 18명과 주둔군 7명이 참전한다. 5명이 전사하고 20명이 귀환한다.','- 7일차부터 7일마다 야간 공세가 온다. 첫 주 6명, 이후 매주 2명씩 늘어난다. 나머지 날은 턴을 끝내면 달이 해로 바뀌며 다음 날이 된다. 패배하면 목표 성을 잃는다.','']
md[4:4]="""## 도시 경영과 병력 모집

- 모집 창은 선택한 수와 한도를 한 줄에 놓는다. 슬라이더 오른쪽 끝을 누르면 최대 인원을 선택한다. 휠로 한 명씩 조절한다.
- 인구는 아침마다 증가한다. 모집 한도는 주민 100명을 남긴 여유 인원과 공유 골드로 지불할 수 있는 인원 중 작은 값이다.
- 확정하면 주민과 골드를 즉시 차감하고 해당 유닛과 합치거나 지정한 칸에 넣는다. 승급 전 유닛은 기존 슬롯에 남는다.
- 공사 중인 도시만 새 모집이 제한된다. 기존 병력을 교환할 수 있다.

| 브랜포드 | 주민 | 공유 골드 | 왕실 기사 | 더 모집 가능 |
|---|---:|---:|---:|---:|
| 모집 전 | 120 | 162 | 46 | 20 |
| 6명 모집 직후 | 114 | 126 | 52 | 14 |
| 14명 추가 모집 직후 | 100 | 42 | 66 | 0 |


## 건물 선행 조건과 도시 티어

열은 도달할 티어, 각 칸은 직접 건설할 건물이다. 선이 합쳐진 곳은 앞의 건물 모두가 필요하다. 같은 열의 건물은 순서를 고를 수 있다. 필수 건물을 모두 완공하고 추가 조건을 충족한 순간 도시 티어가 오른다. 건설을 시작하는 날이 첫 턴이다. 1턴 건물은 즉시, 2턴 건물은 다음 날 완공된다. 각 건물의 효과는 완공 즉시 적용된다.

| 목표 | 건물 | 필요한 선행 건물 | 자원 예시 | 공사 시간 | 효과 또는 조건 |
|---|---|---|---|---|---|
| I | 마을 회관 | 없음 | 20골드 | 1턴 | 시작 도시는 완공 상태 |
| II | 농장 | 마을 회관 | 20골드 | 1턴 | 인구 증가 |
| II | 훈련소 | 마을 회관 | 30골드 | 1턴 | II 달성 시 경비병 모집 |
| III | 시장 | 농장과 훈련소 | 35골드 | 1턴 | 골드 생산 |
| III | 성당 | 농장과 훈련소 | 40골드 + 기적 1 | 2턴 | 신앙 경로 선택 |
| IV | 상단 회관 | 시장과 성당 | 45골드 | 2턴 | 세수 증가 |
| IV | 기사단 본부 | 시장과 성당 | 60골드 + 기적 1 | 2턴 | 지역 점령과 사상 조합 조건 |
| V | 대수로 | 상단 회관과 기사단 본부 | 60골드 | 2턴 | 턴당 인구 증가량 +6명 |
| V | 태양 대성당 | 상단 회관과 기사단 본부 | 90골드 + 기적 1 | 3턴 | 태양의 성배 봉헌 필요 |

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
table+=['','| 선택 | 대상 | 처리 | 화면 |','|---|---|---|---|','| 영웅 | 영지 수비대 | 우클릭으로 이동 후 교전 | 11 → 36 |','| 해방된 영지 | 아군 관할 성 | 주민 이주와 편입 | 36 → 37 |']
if captures:
 table+=['| 영웅 | 독립 거점 | 수비대와 교전한 뒤 도시에서 모집 | 38 → 39 |','| 영웅 | 탐험지 | 한 가지 보상 선택 | 40 → 41 |','| 도시 | 발전 | 특화 건물 또는 학파 선택 | 42 → 43 → 44 |','| 영웅 | 성소와 도시 | 성물 획득 후 방문과 봉헌 | 45 → 46 |','| 출전 영웅 | 공세 | 배치와 실시간 교전 | 47 → 48, 49 |']
if conquest:
 table+=[f'| 레온 | 달샘 | 집결 예고부터 공성, 귀순과 야간 방어까지 | {conquest_start+1} → {conquest_start+6} → {conquest_start+10} |']
if args.wilds:
 table+=[f'| 밀밭 | 관할 성 | 수비대 격퇴 후 이주, 같은 종 모집과 편성 | {wild_start+1} → {wild_start+3} → {wild_start+5} → {wild_start+7} |']
if belfry:
 table+=[f'| 영웅 | 검은 종탑 | 층별 교전과 보상 수령, 메아리 종 | {belfry_start+1} → {belfry_start+2} → {belfry_start+4} |']
md[4:4]=table+['']
for i,r in enumerate(items,1):md.append(f'| {i:02d} | {r[0]} | {r[1]} | {r[2]} |')
md+=['','## 공통 표시 규칙','','- 미발견 대상은 지도, 미니맵, 클릭 영역, 목록, 금고에서 숨긴다. 집결 도시만 이름과 부대, 방향을 예고한다. 이 예고로 시야가 열리지는 않는다.','- 발견한 적 성은 좌클릭으로 정찰한다. 영웅을 선택한 채 적 성을 우클릭하면 공성을 준비한다. 첫 점령 때 귀순자가 합류하고 방문하면 병력을 교환할 수 있다.','- 시설은 발견할 때 지도에, 확보할 때 금고에 표시한다. 단순 획득은 플레이를 막지 않는다.','- 선택한 영웅과 아군 도시 한 쌍의 병력을 미리 확인하고, 도착 후에만 병력을 옮긴다. 시설은 자체 정보만 보인다. 개별 영웅의 파견 버튼은 두지 않는다.','- 낮에는 이동력으로 탐험을 제한한다. 턴 종료를 확정하면 밤이 되고 다음 날 아침에 이동력과 경제가 갱신된다.','- 설명은 설계 주석이다. 게임 화면은 위치, 초상화, 전신 그림, 수량, 진행도, 진영 변화로 의미를 전달한다.','']
for i,r in enumerate(items,1):
 md+=['## %02d   '%i+r[0],'',r[2],'']+['- **'+r[j]+'**  '+r[j+1] for j in (3,5,7)]+['','연결 장면  '+', '.join(f'{int(k):02d} {items[int(k)-1][0]}' for k in r[-1].split(',')),'']
(P/'Entire-World-Screens.md').write_text('\n'.join(md),encoding='utf-8')
