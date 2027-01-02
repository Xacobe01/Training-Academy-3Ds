#!/usr/bin/env python3
"""Cuenta de medallas, logros, experiencia y nivel. Hecha aparte de la app, para comprobarla: tests/logros.py.
Uso: python3 tests/simula.py [historial.txt]   (sin archivo, solo los historiales inventados)"""
import csv,os,random,sys,datetime as D,collections as C
G=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/catalogo/'
LV={};EQ={};NAME={}
for f in('fichas.csv',):
    for r in csv.DictReader(open(G+f,encoding='utf-8-sig'),delimiter=';'): LV[r['codigo']]=r['nivel']; NAME[r['codigo']]=r['ejercicio']
for f in('catalogo.csv',):
    for r in csv.DictReader(open(G+f,encoding='utf-8-sig'),delimiter=';'): EQ[r['codigo']]=r['tipo_app']
MULT={'Inicial':1,'Medio':1.5,'Avanzado':2}
TIER={'C':50,'P':150,'R':400,'E':1000,'L':2500}
TN={'C':'Común','P':'Poco común','R':'Raro','E':'Épico','L':'Legendario'}
# experiencia
SET,SETMAX,DAYS,WEEK,REC,RECMAX=3,20,5,30,15,3
TONMAX,NEWMAX,BW=30000,5,75   # kg que cuentan al dia; estrenos al dia; peso del ejemplo
EXA=[('Estreno','dias',1,15),('Habitual','dias',10,40),('Veterano','dias',50,120),('Más fuerte','mejora',1.25,50),('Mucho más fuerte','mejora',1.75,150)]
def need(n): return 150+50*n          # de n a n+1
def level(x):
    n=1
    while x>=need(n): x-=need(n); n+=1
    return n
def score(c,w,r,s):
    if s: return s
    if EQ.get(c)=='asistido': return None
    return w*(30+r)/30 if w else r
GEN=[]
def A(name,t,f): GEN.append((name,t,f))
for n,t in((1,'C'),(10,'C'),(50,'P'),(100,'P'),(250,'R'),(500,'E'),(1000,'L')): A(f'{n} entrenos',t,lambda s,n=n:s.days>=n)
for n,t in((4,'C'),(12,'P'),(26,'R'),(52,'E'),(104,'L')): A(f'{n} semanas seguidas',t,lambda s,n=n:s.streak>=n)
for n,t in((10,'C'),(100,'P'),(500,'R'),(2000,'E'),(5000,'L')): A(f'{n} toneladas movidas',t,lambda s,n=n:s.vol>=n*1000)
for n,t in((1,'C'),(25,'P'),(100,'R'),(300,'E')): A(f'{n} récords',t,lambda s,n=n:s.recs>=n)
for n,t in((10,'C'),(30,'P'),(75,'R'),(150,'E')): A(f'{n} ejercicios distintos',t,lambda s,n=n:sum(v>=2 for v in s.exd.values())>=n)
def best(c,k,v): return lambda s:s.best[c][k]>=v
for n,t in((1,'P'),(5,'P'),(10,'R'),(20,'E')): A(f'{n} dominadas seguidas',t,best('CA01','r',n))
for n,t in((20,'P'),(50,'R')): A(f'{n} flexiones seguidas',t,best('CO01','r',n))
for n,t in((60,'P'),(180,'R')): A(f'Plancha {n//60} min',t,best('CO15','s',n))
for cs,nm,a in((('BA01','MA01'),'Press banca',((.75,'P'),(1,'R'),(1.5,'E'))),(('BA18',),'Sentadilla',((1,'P'),(1.5,'R'),(2,'E'))),(('BA13','BA14'),'Peso muerto',((1.25,'P'),(2,'R'),(2.5,'E'))),(('MD01',),'Prensa',((1.5,'P'),(2.5,'R'),(4,'E')))):
    for n,t in a: A(f'{nm}: {n} veces tu peso',t,lambda s,cs=cs,n=n:any(s.best[c]['w']>=n*BW for c in cs))
for c,t in(('CA09','E'),('CA25','R'),('CA17','E'),('CA20','E'),('CA30','L'),('CA37','L')): A(f'Primera vez: {NAME[c]}',t,lambda s,c=c:s.exd[c]>=2)
class S: pass
def run(H,show=(0.25,1,2),label='',verbose=False,end=None):
    """H: {dia:[(codigo o nombre,kg,reps,segs)]}"""
    s=S(); s.days=0;s.vol=0;s.recs=0;s.streak=0;s.exd=exd=C.Counter();s.nsets=C.Counter();s.best=C.defaultdict(lambda:C.defaultdict(float))
    xp=C.Counter(); got={}; exgot={}; start={}; wk=C.Counter(); last=None; med=[]; jumps=0; cmpn=0; log=[]
    top=C.defaultdict(float); bands={}; repsat=C.defaultdict(list)
    for d in sorted(H):
        W=d-D.timedelta(d.weekday()); wk[W]+=1; s.days+=1
        if wk[W]==2:
            s.streak=s.streak+1 if last and (W-last).days==7 else 1; last=W; xp['semanas']+=WEEK
        if wk[W]<=DAYS: xp['series']+=SET*min(len(H[d]),SETMAX)
        today=C.defaultdict(list); ton=0; new=0
        for c,w,r,t in H[d]:
            today[c].append((w,r,t)); s.nsets[c]+=1
            a=EQ.get(c)=='asistido'
            if not a and ton<TONMAX: ton+=w*r; s.vol+=w*r
            if exd[c]<2: continue   # las marcas cuentan desde el tercer dia con ese ejercicio
            b=s.best[c]; b['r']=max(b['r'],r); b['s']=max(b['s'],t)
            if not a and r: b['w']=max(b['w'],w)
        m=0
        for c,L in today.items():
            a=EQ.get(c)=='asistido'; old=repsat[c]; exd[c]+=1; rec=False
            if old:
                for w,r,t in L:
                    if t: rec|=t>max(x[2] for x in old)
                    elif a: rec|=(w<min(x[0] for x in old) and r>=3) or r>max([x[1] for x in old if x[0]<=w] or [999])
                    else:
                        tw=max(x[0] for x in old)
                        if w>tw: rec=True
                        elif w>=.8*tw: rec|=r>max([x[1] for x in old if x[0]>=w] or [0])
            sc=[score(c,*x) for x in L]; sc=[x for x in sc if x]
            if sc:
                cmpn+=1
                if old and max(sc)>1.3*max([x for x in(score(c,*o) for o in old) if x] or [9e9]): jumps+=1
                start.setdefault(c,[]); 
                if len(start[c])<3: start[c].append(max(sc))
                top[c]=max(top[c],max(sc))
            old[:]=set(old)|set(L)   # sin repetidas, para que no se eternice
            if rec: m+=1; s.recs+=1
            base=max(start.get(c) or [0])
            k=MULT.get(LV.get(c),1)
            for nm,kind,n,x in EXA:
                ok=exd[c]>=n if kind=='dias' else exd[c]>=10 and base and top[c]>=n*base
                if nm=='Estreno': ok=s.nsets[c]>=2 and new<NEWMAX
                if ok and (c,nm) not in exgot:
                    new+=nm=='Estreno'
                    exgot[c,nm]=d; xp['logros de ejercicio']+=round(x*k/5)*5
        med.append(m); xp['récords']+=REC*min(m,RECMAX)
        for nm,t,f in GEN:
            if nm not in got and f(s): got[nm]=d; xp['logros generales']+=TIER[t]
        log.append((d,sum(xp.values())))
    f=min(H); out=[]
    for y in show:
        l=[x for d,x in log if (d-f).days<=365*y]
        out.append(f'{y} a: nivel {level(l[-1])}' if (max(H)-f).days>=365*y-20 else '')
    n=len(med); print(f'\n== {label}: {n} entrenos, {sum(map(len,H.values()))} series; XP {sum(xp.values())}, NIVEL {level(sum(xp.values()))}'); print('  ',' | '.join(o for o in out if o)); print('  ',dict(xp))
    print(f'   medallas {sum(med)}; por entreno {sum(med)/n:.2f}; últimos 30: {sum(med[-30:])/len(med[-30:]):.2f}; días sin medalla {sum(x==0 for x in med)/n:.0%}; máx {max(med)}; saltos de más del 30 %: {jumps} de {cmpn}')
    print(f'   logros generales {len(got)} de {len(GEN)}; de ejercicio {len(exgot)}', dict(C.Counter(k[1] for k in exgot)))
    if verbose:
        for nm,t,_ in GEN: print('    ',TN[t],'|',nm,'|',got.get(nm,'-'))
    return got,xp,log
def synth(days,years,prog,seed,ex,sets=3,full=False):
    """Inventado: 'ex' por dia de la semana; 'prog' % de mejora al mes, que se va frenando."""
    R=random.Random(seed); H={}; d0=D.date(2025,1,6)
    for i in range(int(365*years)):
        d=d0+D.timedelta(i)
        if d.weekday() not in days or R.random()<(0 if full else .12): continue
        m=i/30.4; g=1+prog*(1-.5**(m/8))*8/.69/8
        L=[]
        for c,w,r,t in ex[days.index(d.weekday())%len(ex)]:
            for _ in range(sets):
                q=R.gauss(1,.03)
                if t: L.append((c,0,0,int(t*g*q)))
                elif w: L.append((c,round(w*g*q/2.5)*2.5,r+R.choice((-1,0,0,1)),0))
                else: L.append((c,0,max(1,int(r*g*q)),0))
        H[d]=L
    return H
P=[('BA01',40,8,0),('MA02',24,10,0),('MA08',20,10,0),('PO13',15,12,0),('MA10',10,12,0),('CO15',0,0,40)]
Q=[('BA18',50,8,0),('MD01',80,10,0),('MP08',35,12,0),('MP09',30,12,0),('CO12',0,15,0),('CO17',0,15,0)]
E=[('BA13',60,6,0),('PO01',40,10,0),('PO06',35,10,0),('MA18',16,10,0),('CA01',0,3,0),('CO01',0,12,0)]
if __name__=='__main__':
    if len(sys.argv)>1:
        H=C.defaultdict(list)
        for l in open(sys.argv[1],encoding='utf-8'):
            p=l.rstrip('\n').split(';')
            if p[0]=='T': day=D.date.fromisoformat(p[1])
            if p[0]=='S': H[day].append((p[3] or p[1],float((p[5] or '0').replace(',','.')),int(p[6] or 0),int(p[7] or 0)))
        run(H,(0.25,.5,1),'Historial de ejemplo',True)
    run(synth([0,2,4],3,.6,1,[P,Q,E]),(0.25,1,2,3),'Principiante, 3 días',True)
    run(synth([2],3,.3,2,[P,Q]),(0.25,1,2,3),'1 día a la semana')
    run(synth([0,1,3,4],5,.3,3,[P,Q,E,P],4),(0.25,1,2,3,5),'4 días, 5 años',True)
    run(synth(list(range(5)),3,.6,1,[P,Q,E],7,True),(0.25,1,2,3),'5 días, 42 series')
    run(synth(list(range(7)),3,.6,1,[P,Q,E],7,True),(0.25,1,2,3),'Los 7 días, 42 series')
    c=list(NAME); run({D.date(2025,1,6):[(x,300,30,0) if EQ[x] not in('corporal','asistido') else (x,0,200,0) for x in c for _ in range(3)]},(0,),'Trampa: un día con los 207',False)
