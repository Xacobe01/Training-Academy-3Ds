#!/usr/bin/env python3
"""logros.py [historial.txt ...]: logros.c tiene que dar lo mismo que la cuenta de tests/simula.py, hecha aparte.
Con historiales inventados y, si se le dan, con archivos de historial: de esos solo dice si coincide, nunca las cifras."""
import sys,os,io,contextlib,subprocess,tempfile,random,datetime as D,collections as C
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,R+'/tests')
import simula as M
T=tempfile.mkdtemp(); S=[f'{R}/source/{x}.c' for x in('logros','extras','bloques','rutinas','ejercicios','core','copias','textos')]
subprocess.run(['gcc','-g','-w','-O1','-fsanitize=address,undefined','-o',T+'/t',R+'/tests/test_logros.c',*S,'-lm'],check=True)
N={'historial':0}
def sets(H,name,kg=75):
    d=f'{T}/{name}'; os.makedirs(d)
    with open(d+'/series.csv','w') as f:
        f.write('fecha;entreno;ejercicio;serie;kg;reps;rir;pin inicio;pin medio;pin final;codigo;segundos;otro lado;mancuernas;barra\n')
        for day in sorted(H):
            n=C.Counter()
            for c,w,r,t in H[day]: n[c]+=1; f.write(f'{day};X;{M.NAME.get(c,c)};{n[c]};{w:.2f};{r};;;;;{c if c in M.NAME else ""};{t or ""};;0;\n')
    if kg: open(d+'/diario.csv','w').write(f'fecha;peso kg;cardio;recuperacion;tipo de dia;entreno;sens. entreno;pasos;agua l;sens. dieta;comida libre;suplementos;notas\n{min(H)};{kg};;;;;;;;;;;\n')
    return d
IDS={}
def ids():
    f=dict(zip('entrenos semanas toneladas récords ejercicios dominadas flexiones'.split(),'LG_DAYS LG_WEEKS LG_TONS LG_RECORDS LG_KINDS LG_PULLUPS LG_PUSHUPS'.split()))
    for nm,_,_ in M.GEN:
        w=nm.split()
        if nm.startswith('Plancha'): i='LG_PLANK%d'%(int(w[1])*60)
        elif nm.startswith('Primera'): i='LG_FIRST'+next(c for c in M.NAME if M.NAME[c]==nm[13:] and c in('CA09','CA25','CA17','CA20','CA30','CA37'))
        elif 'veces' in nm: a,b=nm.split(': '); i={'Press banca':'LG_BENCH','Sentadilla':'LG_SQUAT','Peso muerto':'LG_DEAD','Prensa':'LG_PRESS'}[a]+str(round(float(b.split()[0])*100))
        else: i=f[w[1]]+w[0]
        IDS[nm]=i
ids()
EX=[e[0] for e in M.EXA]
def check(H,name,show=True,slow=True,real=()):
    d=f'{T}/{name}' if real else sets(H,name)
    with contextlib.redirect_stdout(io.StringIO()): got,xp,log=M.run(H,(1,),'')
    r=subprocess.run([T+'/t',d,*(real or (['paso'] if slow else []))],capture_output=True,text=True,env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'))
    assert r.returncode==0,(name,r.stderr[-1500:] if show else 'fallo')
    o=r.stdout.split('\n'); x=list(map(int,o[0].split()[1:])); day=lambda t:str(D.date(1970,1,1)+D.timedelta(int(t)))
    g={l.split()[1]:day(l.split()[2]) for l in o if l.startswith('g ')}
    want={IDS[k]:str(v) for k,v in got.items()}
    for k in('LG_BACK','LG_EARLY','LG_LADDER','LG_EMOM','LG_FULL10'): # no estan en la cuenta del plan
        if k in g: x[3]-=150 if k in('LG_EMOM','LG_FULL10') else 50; del g[k]
    if real: # su peso sale de su diario, que aqui no hay: esos no se comparan
        for a,b in [(k,v) for k,v in want.items() if k[:-2].rstrip('0123456789') in('LG_BENCH','LG_SQUAT','LG_DEAD','LG_PRESS')]: xp['logros generales']-=next(M.TIER[t] for n,t,_ in M.GEN if IDS[n]==a); del want[a]
    y=[xp[k] for k in('series','semanas','récords','logros generales','logros de ejercicio')]
    lv=M.level(sum(xp.values()))
    ok=x==y and g==want
    if show: print('bien' if ok else 'MAL',name,f'{len(H)} dias, nivel {lv}' if ok else (x,y,set(g.items())^set(want.items())),r.stderr.split('\n')[0])
    else: print('bien' if ok else 'MAL: no coinciden '+', '.join(n for n,a,b in zip(('series','semanas','records','generales','de ejercicio'),x,y) if a!=b),name)
    return ok
def azar(seed,days=160):
    q=random.Random(seed); H={}; c=q.sample(list(M.NAME),40)+['CA01','CO01','CO15','CA25','BA01','BA18']; d=D.date(2024,3,1)
    for _ in range(days):
        d+=D.timedelta(q.choice((1,1,2,2,3,5,30 if q.random()<.2 else 2))); L=[]
        for e in q.sample(c,q.randint(1,8)):
            a=M.EQ.get(e)=='asistido'; t=e=='CO15'; k=q.choice((5,20,60,120))
            for _ in range(q.randint(1,5)): L.append((e,0,0,q.randint(10,240)) if t else (e,0 if M.EQ[e]=='corporal' else q.randint(0 if a else 1,40)*2.5 if a else max(1,k+q.randint(-6,10)*1.25),q.randint(1,20),0))
        if q.random()<.3: q.shuffle(L)
        H[d]=L
    return H
if __name__=='__main__':
    ok=True
    for f in sys.argv[1:]:
        H=C.defaultdict(list)
        for l in open(f,encoding='utf-8'):
            p=l.rstrip('\n').split(';')
            if p[0]=='T': day=D.date.fromisoformat(p[1])
            if p[0]=='S': H[day].append((p[3] or p[1],float((p[5] or '0').replace(',','.')),int(p[6] or 0),int(p[7] or 0)))
        N['historial']+=1; ok&=check(H,'historial%d'%N['historial'],False)
        P=os.path.dirname(os.path.dirname(os.path.abspath(f)))+'/rutinas/'
        if os.path.exists(P): ok&=check(H,'historial%d, metido como lo mete la app'%N['historial'],False,real=(f,P+'rutinas.txt',P+'nombres.txt'))
    y=M.synth
    for n,h in(('tres',y([0,2,4],3,.6,1,[M.P,M.Q,M.E])),('uno',y([2],3,.3,2,[M.P,M.Q])),('cinco-anos',y([0,1,3,4],5,.3,3,[M.P,M.Q,M.E,M.P],4)),('siete',y(list(range(7)),2,.6,1,[M.P,M.Q,M.E],7,True))): ok&=check(h,n,slow=n!='siete')
    for s in range(20): ok&=check(azar(s),f'azar{s}')
    sys.exit(not ok)
