"""Mad Titan, sculpted to the supplied character reference. Y up, faces +Z. One rigidly skinned mesh."""
import copy
import math
import json
from pathlib import Path
import numpy as np
from scipy.spatial.transform import Rotation
from council_map import mesh, dump
from council_sculpt import Mason, MATERIALS
from throne_map import light
from hdkit.formats import d2r_model as dm
from hdkit.view import gr2

TAU=math.tau
sin,cos=math.sin,math.cos
MAT=('abyss','onyx','slate','silver','bronze','gold','brass','black',
     'purple','blue','red','orange','green','yellow','fire','heart')
SHADES=((17,22,32),(43,51,70),(76,92,106),(172,193,201),(109,65,41),(227,177,96),
        (169,119,63),(4,6,14),(174,69,255),(43,141,255),(255,45,38),(255,116,26),
        (46,255,124),(255,218,50),(20,189,228),(192,252,255))

class Foundry(Mason):
    """Use one material atlas throughout the set; each joint drives linked rigid parts."""
    def __init__(self):
        super().__init__()
        self.joints=[]
        self.bone=0

    def pivot(self,name,parent,x,y,z):
        self.bone=len(self.joints)
        self.joints.append((name,parent,np.array([x,y,z],float)))

    def face(self,points,material,move=False):
        super().face(points,list(MATERIALS)[MAT.index(material)],self.bone)

    def halo(self,x,y,z,r,thick,mat,n=24,step=5,axis=2,a=0,b=TAU):
        loop=b-a==TAU
        self.tube([np.roll([r*cos(t),r*sin(t),0],axis-2)+[x,y,z]
                   for t in np.linspace(a,b,n,endpoint=not loop)], [thick]*n,mat,step,closed=loop)

    def spike(self,p,q,r,mat,n=5):
        self.tube([p,q],[r,.008],mat,n)

    def slab(self,x,z,sides,layers):
        self.stack(x,z,sides,layers,rot=math.pi/sides)

def bulge(m,x,y,z,rx,ry,rz,key,n=10):
    n=max(5,n-1)
    m.stack(x,z,n,[(y+h*ry,r*rx,r*rz,key) for h,r in
                    [(-1,.11),(-.74,.69),(-.28,.97),(.25,.98),(.76,.67),(1,.11)]])

def strip(m,top,bottom,key,edge='brass',lip=.04,back=False):
    """Quadrilateral plates with a separately modelled rolled edge."""
    assert len(top)==len(bottom)
    for i in range(1,len(top)):
        seq=[top[i-1],bottom[i-1],bottom[i],top[i]]
        a,b,c,d=map(np.asarray,seq)
        if (np.cross(b-a,c-a)[2]<0) != back:
            seq=seq[::-1]
        m.face([seq[0],seq[1],seq[2]],key)
        m.face([seq[0],seq[2],seq[3]],key)
    if lip:
        m.tube(top,[lip]*len(top),edge,5)

def head(m):
    # A recessed face beneath the brow of a three-part crested helmet.
    m.pivot('head','chest',0,12.19,.25)
    m.stack(0,.35,14,[(11.77,.47,.59,'fire'),(11.92,.68,.85,'fire'),
        (12.36,.74,.92,'fire'),(12.88,.84,.96,'fire'),(13.13,.77,.94,'fire'),
        (13.61,.76,.83,'fire'),(13.99,.64,.73,'onyx'),(14.24,.29,.29,'onyx')])
    # Wide lower jaw, folded cheek planes and the closely spaced vertical fluting.
    bulge(m,0,12.025,1.016,.624,.369,.407,'fire',12)
    for k in range(-5,6):
        x=.106*k
        z=1.44-.42*abs(x)**2
        y=11.693+.34*abs(x)**2
        m.tube([(x*.89,y,z-.19),(x,y+.16,z-.032),(x,12.08,z),(x*.95,12.26-.056*abs(k)/5,z-.054)],
               [.019,.052,.059,.044],'heart',6)
    # Mouth corners dip into the cheeks. Individual ivory teeth under the top lip.
    for s in (-1,1):
        m.tube([(0,12.377,1.395),(s*.187,12.363,1.344),(s*.37,12.301,1.253),
                (s*.52,12.232,1.141)],[.104,.126,.084,.013],'black',5)
        for k in range(4):
            x=s*(.038+k*.071)
            y=12.351-.54*x*x
            m.box(x,y,1.477-1.42*x*x,.059,.091,.044,'silver')
        for d in (-1,1):
            m.tube([(0,12.36+d*.084,1.51),(s*.234,12.324+d*.072,1.411),
                    (s*.42,12.287+d*.044,1.254),(s*.5,12.209,1.177)],
                   [.049,.056,.039,.014],'heart' if d<0 else 'fire',6)
        # Eye recess and raised bridge. Small, bright glint above the iris.
        bulge(m,s*.306,12.92,1.219,.263,.093,.092,'abyss',8)
        m.tube([(s*.146,12.90,1.31),(s*.306,12.933,1.328),(s*.48,12.966,1.202)],
               [.007,.053,.008],'silver',6)
        bulge(m,s*.279,12.928,1.362,.045,.054,.021,'blue',6)
        bulge(m,s*.279,12.929,1.381,.024,.044,.023,'black',6)
        m.tube([(s*.055,12.96,1.345),(s*.25,13.053,1.315),(s*.507,13.107,1.135),
                (s*.614,13.08,1.016)],[.066,.129,.114,.054],'fire',7)
        m.tube([(s*.12,12.742,1.266),(s*.4,12.807,1.234),(s*.681,12.835,1.01),
                (s*.692,12.614,.911),(s*.517,12.353,1.119)],
               [.064,.119,.162,.126,.066],'heart',7)
        m.tube([(s*.127,12.641,1.428),(s*.333,12.579,1.303),(s*.571,12.303,1.112),
                (s*.497,12.14,1.141)],[.025,.082,.107,.041],'fire',6)
        m.tube([(s*.05,12.719,1.42),(s*.22,12.589,1.485),
                (s*.31,12.579,1.348)],[.059,.101,.017],'heart',6)
        bulge(m,.164*s,12.562,1.492,.071,.032,.066,'abyss',6)
    m.tube([(0,13.156,1.212),(0,12.928,1.346),(0,12.646,1.527),
            (0,12.561,1.476)],[.107,.11,.157,.089],'heart',7)
    # Brushed steel shell with raised edges and a segmented cheek guard.
    m.stack(0,.119,14,[(12.6,.91,.65,'bronze'),(13.04,.93,.91,'onyx'),
                     (13.34,.916,1.05,'slate'),(13.87,.873,.923,'onyx'),
                     (14.163,.7,.709,'slate'),(14.271,.408,.489,'slate')])
    for s in (-1,1):
        for j,r in enumerate((.055,.33,.609,.834)):
            x=r*s
            z=math.sqrt(1.-r*r)
            h=13.014+.47*r
            m.tube([(x*.64,h,1.511-.48*r*r),(x*.91,h+.162,1.404-.5*r*r),
                    (x,13.94,.26+.94*z),(x*.761,14.197,.12+.57*z),
                    (x*.65,14.287,-.061),(x*.85,14.102,-.54*z),
                    (x,13.55,-.909*z),(x,12.81,-.86*z)],
                   [.029,.11,.123,.119,.105,.114,.133,.079],'brass' if j!=1 else 'abyss',6)
        def mirror(v):return [(s*x,y,z) for x,y,z in v]
        strip(m,mirror([(0,13.281,1.382),(.31,13.462,1.315),(.562,13.56,1.165),
                        (.786,13.59,.861),(.895,13.31,.528)]),
                mirror([(0,13.036,1.469),(.31,13.127,1.397),(.634,13.209,1.174),
                        (.878,13.237,.823),(.956,13.081,.465)]),'brass','gold',.043)
        strip(m,mirror([(.484,12.47,1.096),(.731,12.692,1.084),(.761,13.008,1.047),
                        (.625,13.21,1.112),(.814,13.819,.754)]),
                mirror([(.758,12.139,.93),(.938,12.493,.71),(.967,12.94,.614),
                        (.939,13.26,.592),(.852,13.843,.564)]),'bronze','brass',.063)
        m.tube(mirror([(.566,11.774,.863),(.677,12.281,1.022),
                        (.919,12.76,.624),(.926,13.283,.387)]),
               [.074,.122,.125,.082],'onyx',6)
        m.tube(mirror([(.607,11.749,.91),(.724,12.262,1.069),(.978,12.767,.681)]),
               [.024,.053,.031],'gold',5)
        m.tube(mirror([(.807,11.694,.315),(.949,12.375,.211),(.911,13.31,.174),
                        (.769,13.78,.282)]),[.11,.22,.168,.13],'slate',7)
        m.tube(mirror([(.11,13.184,1.496),(.114,13.92,1.262),(.067,14.297,.254)]),
               [.021,.038,.019],'gold',5)

def cuirass(m):
    m.pivot('chest','pelvis',0,7.37,0)
    m.slab(0,0,16,[(6.91,1.39,.964,'black'),(8.29,1.59,1.061,'onyx'),
          (9.34,1.931,1.203,'abyss'),(10.347,2.351,1.379,'onyx'),
          (10.911,2.3,1.291,'slate'),(11.673,1.39,.913,'bronze'),
          (11.99,.802,.719,'black')])
    m.column(0,.03,12,[(11.36,1.07,'onyx'),(11.749,.99,'bronze'),
                     (12.15,.85,'slate'),(12.43,.822,'onyx')])
    for s in (-1,1):
        # Segmented underarm ribs beneath separate overlapping brass plates.
        for j in range(5):
            y=7.63+j*.49
            x=1.53+j*.167
            z=1.08+j*.073
            m.tube([(s*.459,y-.22,z),(s*x*.79,y+.124,z*.84),(s*x,y+.39,.078),
                    (s*x*.77,y+.271,-z*.809),(s*.36,y+.041,-z)],
                   [.066,.186,.216,.188,.19],'slate' if j%2==0 else 'onyx',6)
            m.tube([(s*.48,y-.349,z),(s*x*.86,y+.091,z*.823),(s*(x+.17),y+.374,.086)],
                   [.026,.047,.061],'brass',5)
        for k in range(4):
            y=7.125+k*.56
            w=.54+k*.128
            z=1.28+k*.079
            def p(x,h,d=0): return (s*x,y+h,z+d)
            strip(m,[p(0,.643),p(w*.62,.692,-.025),p(w,.963,-.116)],
                   [p(0,.17,-.076),p(w*.514,.23,-.098),p(w,.593,-.191)],
                   'brass' if k%2 else 'bronze','gold',.056)
            m.tube([p(0,.32),p(w*.498,.353),p(w*.904,.71,-.09)],
                   [.025,.042,.016],'onyx',5)
            m.tube([p(.03,.192),p(w*.51,.246,-.05),p(w,.558,-.12)],
                   [.027,.041,.018],'gold',4)
        for k in range(3):
            y=9.39+k*.42
            v=1.52+.067*k
            strip(m,[(0,y+.61,v),(.558*s,y+.689,v-.02),(1.267*s,y+.972,v-.25),
                     (1.991*s,y+1.02,.92),(2.28*s,y+.85,.38)],
                    [(0,y+.196,v-.066),(.485*s,y+.241,v-.093),(1.164*s,y+.46,v-.158),
                     (1.83*s,y+.607,.908),(2.173*s,y+.496,.403)],
                    ('bronze','slate','onyx')[k],'brass' if k!=1 else 'onyx',.052)
        # Long raised gorget arch, overhung shoulder edges, reverse armour.
        for back in (False,True):
            def arc(dy,dy2,dz):
                return [(s*x,y+dy+(dy2-dy)*min(x/2.5,1),(z+dz)*(-1 if back else 1))
                        for x,y,z in [(0,10.031,1.777),(.378,10.113,1.764),(.78,10.65,1.599),
                                      (1.412,11.04,1.357),(2.375,11.356,1.001),(2.971,11.39,.679)]]
            strip(m,arc(1.041,.46,-.033),arc(.14,-.121,.021),'brass','gold',.071,back)
            strip(m,arc(.125,-.117,.04),arc(-.1,-.289,-.015),'onyx','bronze',.054,back)
            m.tube(arc(.896,.303,.028),[.046,.048,.077,.089,.084,.011],'gold',5)
            m.tube(arc(.732,.247,.037),[.021,.029,.035,.038,.041,.008],'bronze',5)
            m.tube(arc(.216,-.041,.029),[.049,.052,.065,.069,.081,.033],'brass',5)
        m.tube([(s*.132,9.943,1.752),(s*.207,10.71,1.788),(s*.312,11.049,1.708),
               (s*.946,11.49,.977),(s*1.052,12.22,.079),(s*.928,12.46,-.295)],
               [.044,.071,.061,.123,.151,.031],'gold',6)
        m.tube([(s*.069,10.985,1.823),(s*.293,11.112,1.69),(s*.798,11.577,1.148),
                (s*.938,12.323,.29)],[.024,.059,.164,.13],'slate',6)
        m.tube([(s*.063,7.098,1.056),(s*.791,7.602,1.071),(s*1.342,7.841,.827),
               (s*1.651,8.059,.116),(s*1.239,7.981,-.848),(s*.149,7.72,-1.23)],
               [.121,.158,.147,.218,.204,.19],'brass',6)
        m.tube([(s*.131,7.175,1.213),(s*.813,7.68,1.215),(s*1.34,7.949,.972),
                 (s*1.878,8.173,.132)],[.021,.045,.045,.052],'gold',4)
        m.tube([(s*.085,7.178,-1.1),(s*.45,9.271,-1.36),(s*1.085,10.586,-1.367),
                (s*2.35,11.24,-1.053)],[.12,.191,.339,.14],'bronze',6)
    m.tube([(0,9.939,1.814),(0,10.704,1.759),(0,11.081,1.74)],[.058,.221,.106],'bronze',5)
    m.tube([(0,10.117,1.861),(0,10.674,1.929),(0,11.017,1.836)],[.042,.071,.095],'gold',4)

def sword(m,x):
    # Paired broad bevelled blades, serrations near the handle and a long fuller.
    m.pivot('blade','leftHand',x,5.031,0)
    m.tube([(x,5.031,-1.343),(x,5.031,1.343)],[.169,.169],'black',8)
    for side in (-1,1):
        def p(v,t,d=0): return (x+d,5.031+v*side,t*side)
        m.tube([p(0,.953),p(0,1.083),p(0,1.173)],[.36,.437,.39],'brass',8)
        for sign in (-1,1):
            # Each blade face is split lengthwise into an iron spine and silver cutting edge.
            for lo,hi,tx,ty,key in [
                ((.438,1.05),(.58,5.291),(.323,5.421),(.28,1.05),'onyx'),
                ((.28,1.05),(.323,5.421),(-.351,5.773),(-.264,1.05),'slate'),
                ((-.264,1.05),(-.351,5.773),(-.68,5.328),(-.443,1.05),'silver')]:
                # Normals along +/-X. The reverse side uses the opposite winding.
                v=[p(a,b,c*sign) for (a,b),c in zip((lo,hi,tx,ty),
                       ((.06,.023,.12,.128) if key=='onyx' else
                        (.12,.12,.09,.11) if key=='slate' else (.11,.09,.009,.009)))]
                m.face(v[::sign],key)
            m.tube([p(.171,1.093,.16*sign),p(.18,1.833,.16*sign),p(.13,2.12,.16*sign),
                    p(.135,4.676,.16*sign),p(-.191,4.833,.16*sign)],
                   [.054,.068,.071,.046,.054],'abyss',4)
            m.tube([p(-.192,1.281,.136*sign),p(-.241,3.911,.142*sign)],
                   [.035,.015],'silver',4)
            for k in range(5):
                m.tube([p(.06,1.23+k*.212,.147*sign),p(.392,1.322+k*.212,.143*sign)],
                       [.077,.078],'onyx',4)
        m.tube([p(.412,1.032),p(.573,5.32)],[.082,.04],'abyss',5)
        m.tube([p(.579,5.304),p(-.326,5.749),p(-.661,5.331)],[.029,.11,.034],'silver',5)


def arm(m,s,tag):
    x=2.415*s
    m.pivot(tag+'Arm','chest',x,10.72,0)
    # Thick deltoid and bicep showing between the shoulder cap and vambrace.
    m.stack(x,0,10,[(7.71,.535,.629,'fire'),(8.06,.649,.713,'fire'),
        (8.467,.781,.946,'heart'),(9.144,.846,1.016,'fire'),
        (9.6,.716,.789,'fire'),(10.47,.969,1.085,'abyss'),(10.81,.906,.967,'fire')])
    bulge(m,x+s*.071,9.98,.074,.904,1.05,1.095,'fire',12)
    m.stack(x,0,12,[(9.336,.916,1.016,'onyx'),(9.42,.952,1.041,'brass'),
                  (9.532,.944,1.05,'onyx'),(9.869,.967,1.148,'bronze'),(10.062,.951,1.163,'bronze')])
    m.slab(x,-.018,12,[(10.071,.956,1.163,'black'),(10.26,1.072,1.317,'gold'),
                  (10.383,1.08,1.339,'brass'),(10.807,1.019,1.331,'bronze'),
                  (11.081,.939,1.22,'onyx'),(11.451,.66,1.08,'onyx')])
    # Thin flared swept caps above the sleeve.
    for d in (-1,1):
        def arc(h,z):
            return [(s*(2.02+u),y+h,d*(depth+z)) for u,y,depth in
                   [(0,11.63,.88),(.371,11.608,1.113),(.856,11.471,1.151),
                    (1.219,11.218,.918),(1.57,10.941,.283)]]
        strip(m,arc(.154,-.118),arc(-.43,.094),'brass','gold',.07,d<0)
        strip(m,arc(-.43,.096),arc(-.609,-.039),'onyx','bronze',.073,d<0)
        m.tube(arc(-.146,.035),[.053,.06,.062,.047,.018],'gold',5)
        m.tube([(s*3.294,10.431,d*.707),(s*3.43,10.171,d*.293),
                (s*3.318,9.398,d*.259)],[.056,.186,.078],'brass',5)
    # Swept shoulder bridge joins the two gilded lips from front to back.
    for j in range(4):
        front=arc(.154,-.118)
        front=[(a,b,-c) for a,b,c in front]
        back=arc(.154,-.118)
        points=[front[j],back[j],back[j+1],front[j+1]]
        m.face(points[::s],'bronze')
    m.tube([(2.005*s,11.798,0),(2.39*s,11.826,0),(2.951*s,11.683,0),
            (3.241*s,11.416,0),(3.611*s,11.104,0)],[.034,.073,.072,.054,.03],'gold',5)
    m.pivot(tag+'Forearm',tag+'Arm',x,7.99,0)
    m.slab(x,0,10,[(5.446,.509,.516,'fire'),(6.513,.724,.709,'heart'),
                     (7.43,.703,.776,'fire'),(7.958,.64,.676,'fire'),(8.184,.568,.603,'fire')])
    gold=s>0
    key='brass' if gold else 'slate'
    m.slab(x,0,10,[(5.49,.66,.681,'bronze'),(5.647,.778,.768,'gold' if gold else 'onyx'),
                     (5.741,.786,.796,key),(6.753,.941,.881,'bronze'),(6.934,.973,.959,key),
                     (7.221,1.041,1.032,'gold'),(7.341,.933,.992,'onyx')])
    for d in (-1,1):
        m.tube([(x+s*.759,5.619,.041*d),(x+s*.944,6.158,.213*d),
               (x+s*.913,6.681,.387*d),(x+s*.711,7.296,.732*d)],
               [.085,.119,.111,.184],'bronze' if gold else 'onyx',6)
        m.tube([(x+s*.81,5.619,.05*d),(x+s*1.03,6.158,.215*d),
               (x+s*1.013,6.688,.41*d),(x+s*.821,7.398,.692*d)],
               [.025,.063,.078,.028],'gold',5)
        m.tube([(x+s*.021,5.619,.796*d),(x+s*.254,6.331,.779*d),
               (x+s*.326,7.169,.986*d)],[.089,.115,.163],key,6)
    if gold:
        for j in range(7):
            a=TAU*(j-3)/10
            m.tube([(x+.789*cos(a),5.699,.812*sin(a)),(x+.981*cos(a),6.94,.979*sin(a)),
                    (x+1.062*cos(a),7.25,1.055*sin(a))],
                   [.021,.057,.024],'gold',4)
    m.pivot(tag+'Hand',tag+'Forearm',x,5.627,0)
    m.slab(x,0,8,[(4.618,.478,.586,key if gold else 'abyss'),
                    (4.842,.574,.772,key if gold else 'abyss'),
                    (5.339,.577,.756,key if gold else 'onyx'),
                    (5.621,.524,.536,'bronze'),(5.749,.541,.494,'bronze')])
    for j in range(4):
        z=.34*(j-1.5)
        bend=.36 if gold else .608
        m.tube([(x+s*.42,5.02,z),(x+s*.457,4.687,z),
                (x+s*.346,4.331,z),(x-s*.113,4.24,z),(x-s*bend,4.563,z)],
               [.166,.205,.181,.177,.122],'bronze' if gold else 'abyss',7)
        m.tube([(x+s*.507,4.983,z),(x+s*.55,4.687,z),(x+s*.478,4.331,z),
                (x-s*.119,4.122,z)], [.12,.169,.107,.099],'brass' if gold else 'slate',6)
        if gold:
            m.tube([(x+.429,4.829,z),(x+.63,4.829,z),(x+.718,4.829,z)],
                   [.183,.175,.157],'gold',7)
            bulge(m,x+.754,4.83,z,.119,.139,.135,('red','blue','purple','orange')[j],7)
    m.tube([(x-s*.182,5.464,.534),(x-s*.563,5.36,.743),
            (x-s*.788,4.971,.604),(x-s*.571,4.699,.192)],
            [.19,.249,.238,.143],'brass' if gold else 'abyss',7)
    if gold:
        bulge(m,x-.513,5.31,.931,.171,.189,.146,'green',7)
        m.tube([(x+.48,5.389,0),(x+.689,5.389,0),(x+.781,5.389,0)],
               [.443,.429,.355],'gold',10)
        bulge(m,x+.791,5.389,0,.209,.315,.295,'yellow',9)
        for k in range(7):
            a=TAU*k/7
            m.tube([(x+.785,5.389+.277*sin(a),.28*cos(a)),
                    (x+.691,5.389+.466*sin(a),.458*cos(a))],[.039,.061],'brass',4)
    else:
        sword(m,x)

def leg(m,s,tag):
    x=s*1.036
    m.pivot(tag+'Hip','pelvis',x,6.69,0)
    m.slab(x,0,12,[(3.648,.689,.72,'black'),(4.44,.828,.857,'abyss'),
                     (5.72,.918,1.047,'onyx'),(6.569,.843,.947,'abyss'),(6.97,.759,.92,'black')])
    for d in (-1,1):
        # Cupped thigh plate rotating independently of the hip belt.
        outer=[(s*1.667,6.646,d*.537),(s*1.793,5.9,d*.627),(s*1.789,5.012,d*.604),(s*1.644,4.327,d*.487)]
        ridge=[(s*1.787,6.844,d*.212),(s*1.983,5.948,d*.32),(s*1.927,5.121,d*.233),(s*1.743,4.173,d*.065)]
        strip(m,outer,ridge,'bronze','brass',.063,d<0)
        m.tube([(s*1.731,6.53,d*.58),(s*1.86,5.238,d*.508),
                (s*1.641,4.257,d*.532)],[.05,.076,.031],'gold',5)
    m.pivot(tag+'Knee',tag+'Hip',x,3.719,0)
    m.slab(x,.071,10,[(.664,.543,.594,'black'),(1.33,.593,.729,'onyx'),
                        (2.47,.811,.873,'slate'),(3.21,.823,.849,'abyss'),
                        (3.615,.79,.839,'onyx'),(3.991,.823,.877,'brass'),
                        (4.091,.794,.837,'onyx'),(4.214,.689,.66,'black')])
    for j in (-1,1):
        strip(m,[(x,1.06,.827),(x,2.77,.951),(x,3.287,1.052),(x,4.123,1.193)],
                [(x+j*.441,1.547,.612),(x+j*.677,2.76,.70),
                 (x+j*.702,3.374,.687),(x+j*.537,3.989,.932)],'onyx','brass',.046)
        m.tube([(x+j*.433,1.61,.639),(x+j*.676,2.889,.717),
                (x+j*.701,3.738,.72),(x+j*.27,4.376,.924)],
               [.02,.091,.119,.018],'brass',6)
    m.tube([(x,2.91,1.05),(x,3.743,1.033),(x,4.487,.842)],
           [.036,.523,.249],'bronze',6)
    m.tube([(x,3.166,1.207),(x,3.744,1.568),(x,4.421,1.105)],
           [.014,.107,.019],'gold',5)
    m.pivot(tag+'Boot',tag+'Knee',x,.898,0)
    m.slab(x,.45,10,[(.211,.842,1.334,'black'),(.36,.876,1.364,'slate'),
                  (.452,.857,1.36,'onyx'),(.922,.782,1.258,'abyss'),
                  (1.311,.571,.772,'bronze'),(1.42,.573,.713,'onyx')])
    m.stack(x,1.16,8,[(.361,.733,.788,'onyx'),(.59,.757,.78,'slate'),(.914,.646,.563,'onyx')])
    for j in (-1,1):
        m.tube([(x+j*.631,.57,1.698),(x+j*.653,.94,1.071),(x+j*.426,1.321,.707)],
               [.019,.109,.083],'abyss',5)

def titan():
    m=Foundry()
    m.pivot('root','',0,0,0)
    m.pivot('pelvis','root',0,6.774,0)
    m.slab(0,0,12,[(5.924,1.339,.881,'black'),(6.363,1.709,1.157,'abyss'),
                    (6.987,1.797,1.267,'bronze'),(7.136,1.747,1.294,'onyx'),
                    (7.511,1.58,1.266,'onyx')])
    for s in (-1,1):
        strip(m,[(0,7.088,1.41),(.584*s,7.33,1.338),(.962*s,7.368,1.24)],
                [(0,4.951,1.461),(.501*s,5.222,1.424),(.886*s,5.76,1.229)],
                'abyss','brass',.11)
        m.tube([(0,5.043,1.443),(.51*s,5.339,1.451),(.853*s,5.79,1.286),
                (.956*s,7.269,1.292)],[.084,.099,.081,.071],'bronze',5)
        m.tube([(.071*s,5.159,1.494),(.359*s,5.339,1.493),(.499*s,5.693,1.457),
                (.519*s,7.124,1.427)],[.024,.027,.039,.037],'slate',5)
        m.tube([(s*.043,6.999,1.461),(.639*s,7.232,1.371),(1.651*s,7.689,.466),
                (1.694*s,7.446,-.428),(.387*s,7.079,-1.34)],
               [.112,.158,.136,.154,.107],'brass',7)
    cuirass(m)
    head(m)
    for s,tag in ((-1,'left'),(1,'right')):
        arm(m,s,tag)
        leg(m,s,tag)
    # Share rounded normals across UV seams on skin. Preserve sharp armour edges.
    rounded={}
    for i,((u,v),p) in enumerate(zip(m.uv,m.p)):
        if int(4*v)*4+int(4*u)>=14:
            rounded.setdefault(tuple(p),[]).append(i)
    for indices in rounded.values():
        n=np.array([m.n[i] for i in indices])
        for j,i in enumerate(indices):
            w=n[n@n[j]>.8].mean(0)
            m.n[i]=w/np.linalg.norm(w)
    assert len(m.p)<65536 and len(m.tri)<21845,(len(m.p),len(m.tri))
    return m


def rot(x=0,y=0,z=0):
    return Rotation.from_euler('xyz',[x,y,z]).as_matrix()

def pose(sk,clip,t):
    """Sole IK prevents horizontal sliding while the upper body lifts, recoils or punches."""
    from throne_rise import unit, align, ease
    gait=clip in ('run','walk','walk2')
    stride=sin(TAU*t)*gait
    breath=sin(TAU*t)*(.34 if gait else 1)
    def pulse(a,b,c,d):
        return ease((t-a)/(b-a))*ease((d-t)/(d-c))
    punch=(clip in ('attack1','skill1','skill3'))
    channel=(clip in ('attack2','skill2','skill4','cast'))
    wind=pulse(.0,.28,.31,.52)*punch
    thrust=pulse(.31,.52,.57,.97)*punch
    gather=pulse(.01,.42,.51,.85)*channel
    release=pulse(.43,.64,.65,.99)*channel
    flinch=pulse(.01,.3,.44,.99)*(clip in ('knockback','gethit','block'))
    dying=clip in ('death','dead')
    if clip=='dead': t=1.
    stagger=pulse(0,.15,.23,.49)*dying
    fall=ease((t-.18)/.56)*dying
    sink=ease((t-.61)/.39)*dying
    base=np.array(sk.rest_locals())
    P=sk.worlds(base)
    ref=P[:,:3,3].copy()
    i=sk.idx
    yaw=.15*stride-.136*wind+.19*thrust
    pelvis=ref[i['pelvis']]+[.165*stride,.13*stride**2-.31+.065*breath-.16*wind-.21*thrust
                              -.19*release-2.67*fall,.61*thrust-.19*wind-.09*flinch-.32*fall]
    legs=[]
    for s,k in ((-1,'left'),(1,'right')):
        h,j,b=[i[k+n] for n in ('Hip','Knee','Boot')]
        # Stance foot travels backwards at constant speed. Swing foot arcs clear.
        f=(t+(.5 if s>0 else 0))%1
        z=(1-4*f if f<.5 else -1+2*ease((f-.5)*2))*(1.12 if clip=='run' else .94)
        foot=ref[b]+[s*.17, .81*max(0,-sin(f*TAU))**2*gait, z if gait else -.36*s]
        offset=rot(y=yaw)@(ref[h]-ref[i['pelvis']])
        u,v=ref[j]-ref[h],ref[b]-ref[j]
        a,c=-u[1],-v[1]
        dx,_,dz=pelvis+offset-foot
        pelvis[1]=min(pelvis[1],foot[1]-offset[1]+math.sqrt((a+c-.026)**2-dx**2-dz**2))
        legs.append((s,h,j,b,offset,foot,u,v,a,c))
    P[i['pelvis'],:3,3]=pelvis
    P[i['pelvis'],:3,:3]=rot(y=yaw)
    for s,h,j,b,offset,foot,u,v,a,c in legs:
        hip=pelvis+offset
        delta=foot-hip
        axis=unit(delta)
        length=np.linalg.norm(delta)
        along=.5*(length+(a*a-c*c)/length)
        pole=np.array([.19*s,0.,1.])
        knee=hip+along*axis+unit(pole-axis*(axis@pole))*math.sqrt(max(0,a*a-along*along))
        for index,pos,R in ((h,hip,align(u,knee-hip)),(j,knee,align(v,foot-knee)),
                            (b,foot,rot(y=.16*s))):
            P[index,:3,3]=pos
            P[index,:3,:3]=R
    # A1 is a leg-driven cut. A2 casts with the gem-set left gauntlet.
    pitch=.026*breath-.135*wind+.234*thrust-.14*gather+.151*release-.28*flinch-.29*stagger+1.23*fall
    turn=-.12*stride-.72*wind+.61*thrust+.34*gather-.54*release
    controls={'chest':rot(pitch,turn,.04*stride+.148*wind-.067*thrust),
              'head':rot(-.083-.58*pitch,-turn*.79, .019*breath)}
    for side,tag in ((-1,'left'),(1,'right')):
        shoulder=.19+.26*stride*side+.038*breath-.23*flinch-.71*fall
        elbow=-.64-.054*breath-.45*flinch
        swing=.284+.07*wind+.29*fall
        if side<0:
            shoulder+=-.68*wind-1.397*thrust+.11*gather+.24*release
            elbow+=-.33*wind+.48*thrust
            swing+=.66*wind-.14*thrust
        else:
            shoulder+=-.46*wind+.55*thrust-.52*gather-1.41*release
            swing+=.42*wind+.19*gather-.096*release
            elbow+=-1.22*gather+.337*release
        controls.update({tag+'Arm':rot(shoulder,-side*.166,side*swing),
                         tag+'Forearm':rot(elbow,-side*.13,0),
                         tag+'Hand':rot(.139+.07*gather,-.94-.39*gather if side>0 else .03,side*-.081)})
    for j,key in enumerate(sk.names):
        if key in controls or key=='blade':
            P[j]=P[sk.parent[j]]@base[j]
            if key=='blade':
                # Maintain the weapon's edge angle across wrist pronation.
                P[j,:3,:3]=rot(.565+.081*stride-.809*wind-.56*thrust-.252*fall,
                               .313-1.399*wind+.58*thrust+.18*stride,-.08-.47*wind+.18*thrust)
            else:
                P[j,:3,:3]=P[j,:3,:3]@controls[key]
    if dying:
        for j,key in enumerate(sk.names):
            if key!='root':
                P[j,1,3]-=22*sink
    return P


def skeleton(tree,sculpt):
    sk=tree['Skeletons'][0]
    tmpl=sk['Bones'][0]
    bones=[]
    names=[k for k,_,_ in sculpt.joints]
    for k,parent,p in sculpt.joints:
        b=copy.deepcopy(tmpl)
        b['Name']=k
        idx=names.index(parent) if parent else -1
        b['ParentIndex']=idx
        assert idx<len(bones)
        b['Transform']=dm.Transform(7,list(p-sculpt.joints[idx][2] if idx>=0 else p),[0.,0.,0.,1.],list(np.eye(3).ravel()))
        inv=np.eye(4)
        inv[3,:3]=-p
        b['InverseWorldTransform']=inv.ravel().tolist()
        b['LODError']=0.
        b['ExtendedData']=None
        bones.append(b)
    sk['Name']='root'
    sk['Bones']=bones
    for model in tree['Models']:
        model['Name']='root'
        model['Skeleton']=sk
    assert gr2.Skeleton(sk).bind_error()<1e-5

def actor(root,out,m,maps,name):
    from throne_rise import encode
    old='pylon_test'
    src=Path('hd/character/enemy')/old
    dst=src.parent/name
    state=json.loads((root/src/(old+'_state_machine.json')).read_text().replace(old,name))
    dump(out/dst/(name+'_state_machine.json'),state)
    g,tree=mesh.load_model(root/src/'skeleton'/(old+'.skeleton'))
    skeleton(tree,m)
    file=out/dst/'skeleton'/(name+'.skeleton')
    mesh.write_model(g,tree,file)
    sk=gr2.Skeleton(mesh.load_model(file)[1]['Skeletons'][0])
    assert sk.bind_error()<1e-5
    g,tree=mesh.load_model(root/src/'torso_lod0.model')
    skeleton(tree,m)
    ids=np.zeros((len(m.p),4),int)
    weights=np.zeros_like(ids,float)
    ids[:,0]=m.moving
    weights[:,0]=1.
    body='legs_loShape'
    mesh.replace_with_mesh(tree,body,np.array(m.p),np.array(m.n),np.array(m.uv),np.array(m.tri),
                            bone_idx=ids,weights=weights,bones=sk.names)
    mesh.set_maps(tree,body,maps)
    mesh.write_model(g,tree,out/dst/'torso_lod0.model')
    unit=json.loads((root/src.with_suffix('.json')).read_text().replace(old,name))
    unit['name']=name
    material=tree['Meshes'][0]['MaterialBindings'][0]['Material']
    unit['dependencies']['textures']=[{'path':p} for p in dict.fromkeys(
        mp['Map']['Texture']['FromFileName'] for mp in material['Maps'])]
    color=(1.,.568,.207) if name=='ws_titan' else (1.,.04,.02)
    light(unit,name+'_rim',(0,1.64,2.67),700,4.1,'head',(.305,.474,.785) if name=='ws_titan' else color)
    light(unit,name+'_stones',(1.,-.51,.29),1950,5.3,'rightHand',color)
    dump(out/dst.with_suffix('.json'),unit)

    path=Path('animation/combined.animations')
    g,tree=mesh.load_model(root/src/path)
    base=tree['Animations'][0]
    group=base['TrackGroups'][0]
    tmpl=group['TransformTracks'][0]
    records=[]
    expected={}
    for target in sorted(set(item['name'] for item in state['animations'])):
        duration={'attack1':.8,'attack2':.8192,'walk':1.16,'walk2':1.16,'run':.76,'neutral':2.8,
                  'cast':.89,'death':1.52,'dead':.3}.get(target,.74)
        times=np.linspace(0,duration,round(duration*30)+1)
        frames=np.stack([pose(sk,target,t/duration) for t in times])
        if target in ('walk','neutral','walk2','run'):
            assert np.allclose(frames[0],frames[-1],atol=1e-4)
        a=copy.deepcopy(base)
        a['Name']=target
        tg=a['TrackGroups'][0]
        tg['Name']='root'
        tracks=[]
        for k in sorted(sk.names):
            tr=copy.deepcopy(tmpl)
            tr['Name']=k
            tracks.append(tr)
        tg['TransformTracks']=tracks
        tg['TransformLODErrors']=[]
        tg['VectorTracks']=[]
        tg['TextTracks']=[]
        tg['LoopTranslation']=[0.,0.,0.]
        tg['PeriodicLoop']=None
        encode(a,sk,times,frames,dm)
        records.append(a)
        expected[target]=times,frames
    tree['Animations']=records
    tree['TrackGroups']=[a['TrackGroups'][0] for a in records]
    mesh.write_model(g,tree,out/dst/path)
    clips=gr2.load_clips((out/dst/path).read_bytes(),sk)
    assert set(clips)==set(expected)
    points=np.column_stack([np.asarray(m.p),np.ones(len(m.p))])
    boxes=[]
    for j in range(len(sk.names)):
        subset=points[ids[:,0]==j,:3]
        if len(subset):
            corners=np.array(np.meshgrid(*zip(subset.min(0),subset.max(0)))).reshape(3,-1).T
            boxes.append(np.column_stack([corners,np.ones(8)])@sk.iwt[j].T)
        else:
            boxes.append(np.zeros((8,4)))
    lo,hi=np.zeros(3),np.zeros(3)
    for k,clip in clips.items():
        times,frames=expected[k]
        for sec,f in zip(times,frames):
            p=gr2.pose_at(sk,clip,sec)
            assert np.allclose(p.worlds,f,atol=.0002),(k,sec,np.max(abs(p.worlds-f)))
            box=(p.worlds@np.asarray(boxes).transpose(0,2,1))[:,:3,:]
            lo=np.minimum(lo,box.min((0,2)))
            hi=np.maximum(hi,box.max((0,2)))
    bounds=(np.floor(lo-.2).tolist(),np.ceil(hi+.2).tolist())
    print(name,len(sk.names),'bones,',len(clips),'clips,',len(m.tri),'triangles. Bounds:',bounds,flush=True)
    return 'data/'+dst.as_posix()+'/torso.model',dict(bounds=bounds,model_type=256,
            lods=[dict(meshes=[dict(bounds=bounds,layer=1,bones=len(sk.names),format=4)])])




