#!/usr/bin/env python3
"""borrado.py historial.txt workout_data.csv equivalencias.csv : borrar datos y meter el historial, con apagones en cada escritura."""
import subprocess,os,shutil,sys,tempfile,csv,collections,datetime as D
from concurrent.futures import ThreadPoolExecutor
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); T=tempfile.mkdtemp(); HI=os.path.abspath(sys.argv[1])
src=[f'{R}/source/{f}' for f in('core.c','copias.c','textos.c')]
def cc(o,*a): subprocess.run(['gcc','-g','-w',*a,'-o',f'{T}/{o}','-lm'],check=True)
with ThreadPoolExecutor() as p: list(p.map(lambda a:cc(*a),[('san','-fsanitize=address,undefined',R+'/tests/copias_cli.c',*src),('cli','-O2',R+'/tests/copias_cli.c',*src),('corte','-O2',R+'/tests/corte.c')]))
def run(d,*a,cut=None,b='cli'):
    c=[f'{T}/{b}',d,*map(str,a)]
    if cut is not None: c=[f'{T}/corte',str(cut),f'{T}/cli',d,*map(str,a)]
    r=subprocess.run(c,capture_output=True,text=True,env=dict(os.environ,PRUEBA_DIR=d,ASAN_OPTIONS='detect_leaks=0'))
    assert cut is not None or r.returncode==0,(a,r.returncode,r.stderr[-2000:]); return r
A=lambda d:d+'/3ds/bigtrain'
def files(d):
    o={}
    for r,ds,fs in os.walk(A(d)):
        ds[:]=[x for x in ds if x not in('copias','recuperar')]
        for f in fs:
            if not f.endswith(('.bak','.tmp')): p=os.path.join(r,f); o[os.path.relpath(p,A(d))]=open(p,'rb').read()
    return o
new=lambda n:(shutil.rmtree(f'{T}/{n}',ignore_errors=True),os.makedirs(f'{T}/{n}/3ds'),f'{T}/{n}')[2]
def clone(a,n): d=f'{T}/{n}'; shutil.rmtree(d,ignore_errors=True); shutil.copytree(a,d); return d
def same(x,y): return x=={k:v for k,v in y.items()}
# ---- borrar
b=new('base'); run(b,'fill',60); open(A(b)+'/bloques.csv','w').write('fecha;entreno;ejercicio;codigo;formato;cada;reps previstas;reps hechas;completos;de;reps de mas;segundos;con pausa;junto a\n2026-06-01;A;B;CA04;emom;1;36;36;9;9;0;540;0;\n'); [open(A(b)+'/'+s+f,'w').write('#\n') for s in('','perfil2/') for f in('hoy.txt','logros.txt')]; run(b,'make'); f0=files(b)
print(sorted(f0))
for what,sub in(('0',''),('perfil2','perfil2/'),('todo',None)):
    d=clone(b,'w'+what); assert run(d,'wipe',what,b='san').stdout.strip()=='0'
    want={} if sub is None else {k:v for k,v in f0.items() if k not in(sub+'series.csv',sub+'tiempos.csv',sub+'bloques.csv',sub+'hoy.txt',sub+'logros.txt')}
    assert files(d)==want,(what,sorted(files(d))); cop=os.listdir(A(d)+'/copias'); assert any(x.startswith('antes-de-borrar') for x in cop),cop
    assert not os.path.exists(d+'/Training Academy/datos.zip')
    v=clone(b,'v'+what); os.rename(v+'/Training Academy',v+'/Big Training Academy'); o=open(v+'/Big Training Academy/datos.zip','rb').read(); assert run(v,'wipe',what,b='san').stdout.strip()=='0' and run(v,'offer').stdout.split()[0]=='0' and open(v+'/Big Training Academy/datos.zip','rb').read()==o # la de cuando se llamaba «Big», intacta y sin ofrecerse
    assert run(d,'offer').stdout.split()[0]=='0',what
    run(d,'cuenta'); assert run(d,'offer').stdout.split()[0]=='0' # al abrirla otra vez tampoco
    z=[A(d)+'/copias/'+x for x in cop if 'borrar' in x][0]; assert run(d,'restore',z).stdout.strip()=='0'; g=files(d); assert all(g.get(k)==v for k,v in f0.items()),what
    def cut(i):
        d=clone(b,f'c{what}-{i}'); r=run(d,'wipe',what,cut=i); run(d,'resume'); g=files(d); ok='nada' if g==f0 else 'todo' if g==want else None
        assert ok,(what,i,sorted(g)); shutil.rmtree(d); return ok,r.returncode
    with ThreadPoolExecutor(8) as p: res=list(p.map(cut,range(0,90)))
    print('borrar',what,'apagones',collections.Counter(res))
# ---- historial
rows=list(csv.DictReader(open(sys.argv[2],encoding='utf-8-sig'))); eq={e['hevy']:e for e in csv.DictReader(open(sys.argv[3],encoding='utf-8'),delimiter=';')}
PL=open(os.environ['PLAN'],encoding='utf-8').read(); CT={r['ejercicio']:r['codigo'] for r in csv.DictReader(open(R+'/catalogo/catalogo.csv',encoding='utf-8-sig'),delimiter=';')}
CT.update(l.strip().split(';') for l in open(os.path.dirname(os.environ['PLAN'])+'/nombres.txt',encoding='utf-8') if l.count(';')==1); mine={CT[l.split(' | ')[0]] for l in PL.splitlines() if ' | ' in l and l[0]!='#' and l.split(' | ')[0] in CT}
P=lambda s:D.datetime.strptime(s,'%d %b %Y, %H:%M'); G=collections.defaultdict(list)
for x in rows: e=eq[x['exercise_title']]; G[e['nombre'] if not e['clave'] or e['clave'] in mine else e['clave']].append(x)
h=new('h'); out=run(h,'historial',HI,b='san').stdout; print('vacia',out.strip()); assert out.split()[0]=='123'
c=run(h,'cuenta',b='san').stdout.splitlines(); print(c[0],'|',c[-1])
W={(x['start_time'],x['end_time'],x['title']) for x in rows}
assert c[0].startswith(f'series {len(rows)} dias {len({P(w[0]).date() for w in W})} segundos {int(sum((P(w[1])-P(w[0])).total_seconds() for w in W))} ')
t=list(csv.reader(open(A(h)+'/tiempos.csv',encoding='utf-8'),delimiter=';'))[1:]; assert len(t)==123 and sorted((x[0],x[2][:5],x[4]) for x in t)==sorted((f'{P(w[0]):%Y-%m-%d}',f'{P(w[0]):%H:%M}',str(int((P(w[1])-P(w[0])).total_seconds()))) for w in W)
s=list(csv.reader(open(A(h)+'/series.csv',encoding='utf-8'),delimiter=';'))[1:]
key=lambda d,n,w,r,q:(d,n,round(float(str(w or 0).replace(',','.')),2),int(float(r or 0)),int(float(q or 0)))
assert collections.Counter(key(x[0],x[2],x[4],x[5],x[11]) for x in s)==collections.Counter(key(f"{P(x['start_time']):%Y-%m-%d}",eq[x['exercise_title']]['nombre'],x['weight_kg'],x['reps'],x['duration_seconds']) for x in rows)
print('serie a serie, igual que el archivo:',len(s))
for l in c[1:-1]: # mejor marca de cada ejercicio, con la formula de la app
    k,name,n,w,r,q=l.split('|'); v=G[k]; assert int(n)==len(v),l
    if q!='0': assert int(q)==max(int(x['duration_seconds']) for x in v),l; continue
    sc=lambda w,r:(-w if k in('Dominadas con goma','CA04') else w*(30+r)/30 if w else r,r); best=max(sc(float(x['weight_kg'] or 0),int(x['reps'])) for x in v)
    got=sc(int(w)/100,int(r)); assert abs(got[0]-best[0])<0.2,(l,best)
print('mejores marcas de',len(c)-2,'ejercicios, bien')
f1=files(h); assert run(h,'historial',HI).stdout.split()[0]=='-2'; assert files(h)==f1; print('dos veces, igual')
# en una consola con cosas: manda lo suyo
k=new('k'); os.makedirs(A(k)); H=open(A(h)+'/series.csv',encoding='utf-8').readline()
open(A(k)+'/perfiles.txt','w').write('1;Ana\n2;'+open(HI,encoding='utf-8').readline().strip().split(';')[1].upper()+'\nactivo;1\n'); os.makedirs(A(k)+'/perfil2'); open(A(k)+'/perfil2/datos.txt','w').write('formato=2\n')
b1=[i for i,l in enumerate(open(HI,encoding='utf-8')) if l.startswith('T;')]
L=open(HI,encoding='utf-8').read().splitlines()
def has(i,n): # el entreno que empieza en i lleva ese ejercicio
    for x in L[i+1:]:
        if x.startswith('T;'): return False
        if x.startswith(f'S;{n};'): return True
    return False
dd,R1=[L[i].split(';')[1:3] for i in b1 if has(i,'Press banca')][-1]; R2=[L[i].split(';')[2] for i in b1 if has(i,'Prensa de piernas')][-1]
mineS=f'{dd};{R1};Press banca;1;99;1;2;;;;;;;2;\n2026-12-30;{R2};Prensa de piernas;1;200;10;2;;;;;;;0;\n'
open(A(k)+'/perfil2/series.csv','w').write(H+mineS); open(A(k)+'/perfil2/tiempos.csv','w').write(f'fecha;a;b;c;d\n{dd};{R1};17:00:00;100;200\n2026-12-30;{R2};17:00:00;60;\n')
f2=files(k); d=clone(k,'k2'); o=run(d,'historial',HI).stdout; print('con cosas',o.strip()); assert o.split()[1]=='1'
s2=open(A(d)+'/perfil2/series.csv',encoding='utf-8').read(); assert all(l in s2 for l in mineS.splitlines()); n=[l for l in s2.splitlines() if l.startswith(dd) and ';Press banca;' in l]; assert len(n)==1,n
t2=open(A(d)+'/perfil2/tiempos.csv',encoding='utf-8').read().splitlines(); assert t2[-1]==f'2026-12-30;{R2};17:00:00;60;' and len(t2)==125,(t2[-2:],len(t2)); assert 'series.csv' not in files(d) or files(d).get('series.csv')==f2.get('series.csv')
assert any(x.startswith('antes-del-historial') for x in os.listdir(A(d)+'/copias'))
okf=files(d); full={x:okf[x] for x in okf if x!='perfiles.txt'}
def hc(i):
    d=clone(k,f'hc{i}'); r=run(d,'historial',HI,cut=i); run(d,'resume'); run(d,'historial',HI); g=files(d); g.pop('perfiles.txt'); w=dict(full)
    a=sorted(g['perfil2/series.csv'].splitlines()); import difflib; B=sorted(w['perfil2/series.csv'].decode().splitlines()); a=[x.decode() for x in a]; Q=lambda l:sorted(';'.join(x.split(';')[:1]+x.split(';')[2:]) for x in l); a,B=Q(a),Q(B); assert a==B,(i,'series',[x for x in difflib.unified_diff(B,a,lineterm='',n=0)][:8]); X=lambda z:Q(z['perfil2/tiempos.csv'].decode().splitlines()); assert X(g)==X(w),(i,'tiempos',len(g['perfil2/tiempos.csv'].splitlines()),len(w['perfil2/tiempos.csv'].splitlines())); shutil.rmtree(d); return r.returncode
with ThreadPoolExecutor(8) as p: print('historial, apagones',collections.Counter(p.map(hc,range(0,80))))
# tras borrar los entrenos no vuelve; tras empezar de cero, si
d=clone(h,'z'); run(d,'wipe','0'); assert run(d,'historial',HI).stdout.split()[0]=='-2'; run(d,'wipe','todo'); assert run(d,'historial',HI).stdout.split()[0]=='123'
# una linea a la que le falta una casilla
d=clone(h,'l'); L=open(A(d)+'/series.csv',encoding='utf-8').read().splitlines()
x=L[5].split(';'); L[5]=';'.join(x[:4]+x[5:]); L[9]=L[9].rstrip(';'); open(A(d)+'/series.csv','w').write('\n'.join(L)+'\n')
o=run(d,'cuenta',b='san').stdout; print('falta una casilla:',o.splitlines()[0]); assert o.startswith('series 2098 '); assert os.path.exists(A(d)+'/series-original.csv')
shutil.rmtree(T); print('borrado e historial: todo correcto')
