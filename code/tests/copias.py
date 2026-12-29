#!/usr/bin/env python3
"""copias.py corte.c : pruebas de datos.zip y de recuperarlo. Con apagones en cada escritura."""
import subprocess,os,shutil,sys,tempfile,zipfile,time
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); T=tempfile.mkdtemp()
src=[f'{R}/source/{f}' for f in('core.c','copias.c','textos.c')]
def cc(o,*a): subprocess.run(['gcc','-g','-w',*a,'-o',f'{T}/{o}','-lm'],check=True)
cc('san','-fsanitize=address,undefined','-fno-sanitize-recover=undefined',R+'/tests/copias_cli.c',*src); cc('cli','-O2',R+'/tests/copias_cli.c',*src); cc('corte','-O2',sys.argv[1])
def run(d,*a,cut=None,b='san'):
    c=[f'{T}/{b}',d,*map(str,a)]
    if cut is not None: c=[f'{T}/corte',str(cut),f'{T}/cli',d,*map(str,a)]
    r=subprocess.run(c,capture_output=True,text=True,env=dict(os.environ,PRUEBA_DIR=d,ASAN_OPTIONS='detect_leaks=1'))
    assert cut is not None or r.returncode==0,(a,r.returncode,r.stderr[-3000:]); return r
D=lambda d:d+'/3ds/bigtrain'; Z=lambda d:d+'/Training Academy/datos.zip'
def files(d):
    o={}
    for r,ds,fs in os.walk(D(d)):
        ds[:]=[x for x in ds if x not in('copias','recuperar')]
        for f in fs:
            if not f.endswith(('.bak','.tmp','.3dsx')): p=os.path.join(r,f); o[os.path.relpath(p,D(d))]=open(p,'rb').read()
    return o
n=[0]
def new(o=None):
    n[0]+=1; d=f'{T}/d{n[0]}'
    if o: shutil.copytree(o,d)
    else: os.makedirs(D(d))
    return d
def wipe(d): shutil.rmtree(D(d))
a=new(); run(a,'fill',60); A=files(a); assert 'perfil2/series.csv' in A
assert run(a,'offer').stdout.split()[0]=='0'; assert run(a,'stale').stdout=='1\n'; assert run(a,'make').stdout=='0\n'; assert run(a,'stale').stdout=='0\n'
z=zipfile.ZipFile(Z(a)); assert z.testzip() is None; assert {i:z.read(i) for i in z.namelist() if i!='copia.txt'}==files(a); A=files(a); print(z.read('copia.txt').decode())
# app desinstalada: se ofrece, no se pisa, y vuelve todo
b=new(a); wipe(b); assert run(b,'offer').stdout=='1 120 2\n'; assert run(b,'make').stdout=='0\n'; assert zipfile.ZipFile(Z(b)).namelist()==z.namelist(); assert run(b,'offer').stdout=='1 120 2\n'
assert run(b,'restore',Z(b)).stdout=='0\n'; assert files(b)==A
# de cero: se queda con su fecha y no se vuelve a ofrecer
c=new(a); wipe(c); assert run(c,'aside').stdout=='1\n'; assert run(c,'offer').stdout.split()[0]=='0'; assert len(run(c,'list').stdout.splitlines())==1; 
# rehecho en un ordenador: comprimido, dentro de una carpeta, con basura de Mac; y nombres malos
for root in('','Mi copia/'):
    b=new(a); os.remove(Z(b)); y=zipfile.ZipFile(Z(b),'w',zipfile.ZIP_DEFLATED)
    for i in z.namelist(): y.writestr(root+i,z.read(i))
    y.writestr('__MACOSX/._copia.txt','x'); y.writestr(root+'../../malo.csv','x'); y.writestr(root+'../malo.csv','x'); y.writestr('/tmp/malo.csv','x'); y.close(); wipe(b)
    assert run(b,'offer').stdout.startswith('1 120'); assert run(b,'restore',Z(b)).stdout=='0\n'; assert files(b)==A; assert not [f for r,_,fs in os.walk(b) for f in fs if 'malo' in f]
# estropeados
raw=open(Z(a),'rb').read()
for k,t in enumerate([b'',raw[:100],raw[:len(raw)//2],raw[:-10],raw[:3000]+b'XX'+raw[3002:]]+[raw[:i]+bytes([raw[i]^255])+raw[i+1:] for i in range(0,len(raw),max(1,len(raw)//150))]):
    b=new(a); open(Z(b),'wb').write(t); r=run(b,'restore',Z(b)).stdout; assert (r=='0\n' and files(b)==A) or (r!='0\n' and files(b)==A),(k,r,set(files(b))^set(A)); shutil.rmtree(b)
b=new(a); shutil.copy(Z(b),b+'/Training Academy/datos-anterior.zip'); open(Z(b),'wb').write(raw[:3000]+b'XX'+raw[3002:]); wipe(b); assert run(b,'restore',Z(b)).stdout=='0\n' and files(b)==A
# formato mas nuevo
b=new(a); y=zipfile.ZipFile(Z(b),'w'); [y.writestr(i,z.read(i).replace(b'formato=2',b'formato=9') if i=='copia.txt' else z.read(i)) for i in z.namelist()]; y.close(); assert run(b,'restore',Z(b)).stdout=='3\n'; assert run(b,'make').stdout=='3\n'
# datos menos que la copia: la de antes se aparta
b=new(a); t=A['series.csv'].decode().splitlines(True); open(D(b)+'/series.csv','w').write(''.join(t[:9])); os.remove(D(b)+'/perfil2/series.csv'); run(b,'make'); l=run(b,'list').stdout; assert 'datos-2026-12-25.zip' in l,l
# una al mes, quedan tres
b=new(a)
for m in range(6): run(b,'month','x',20812+31*m)
l=sorted(f for f in os.listdir(D(b)+'/copias') if f[4]=='-'); assert len(l)==3 and l[-1]=='2027-05.zip',l
# apagones al hacerla: siempre queda una entera, y la siguiente sale bien
e=new(a); run(e,'fill',90); E=files(e); w=new(e); N=int(run(w,'make',cut=0).stderr.split('ESCRITURAS ')[1].split()[0])
for k in range(1,N+1):
    d=new(e); run(d,'make',cut=k); o=run(d,'offer') ; x=new(d); wipe(x); o=run(x,'offer').stdout.split(); assert o[0]=='1' and o[1] in('120','180'),(k,o)
    assert run(x,'restore',Z(x) if os.path.exists(Z(x)) else x+'/Training Academy/datos-nuevo.zip').stdout=='0\n'; assert files(x) in(A,E),k
    assert run(d,'make').stdout=='0\n' and files(d)==E; shutil.rmtree(x); x=new(d); wipe(x); assert run(x,'restore',Z(x)).stdout=='0\n' and files(x)==E,k; shutil.rmtree(x); shutil.rmtree(d)
print('apagones al copiar',N)
# apagones al recuperar, sobre una app vacia y sobre otros datos; y otro apagon al seguir
for vacia in(True,False):
    s=new(e); shutil.copy(Z(a),Z(s)); 
    if vacia: wipe(s)
    B={} if vacia else E; w=new(s); N=int(run(w,'restore',Z(w),cut=0).stderr.split('ESCRITURAS ')[1].split()[0]); assert files(w)==A
    for k in range(1,N+1):
        d=new(s); run(d,'restore',Z(d),cut=k); run(d,'resume',cut=1+k%7); run(d,'resume'); f=files(d); assert f in(A,B) or (vacia and not f),(vacia,k,set(f)^set(A)); assert not os.path.exists(D(d)+'/recuperar/lista.txt'); shutil.rmtree(d)
    print('apagones al recuperar',N)
# la carpeta de cuando se llamaba «Big Training Academy»: solo ella, solo la nueva y las dos
V=lambda d:d+'/Big Training Academy'; old=lambda d:{f:open(V(d)+'/'+f,'rb').read() for f in sorted(os.listdir(V(d)))}
def solo_vieja(o):
    d=new(o); os.rename(os.path.dirname(Z(d)),V(d)); q=zipfile.ZipFile(V(d)+'/datos.zip'); m={i:q.read(i) for i in q.namelist()}; q.close(); y=zipfile.ZipFile(V(d)+'/datos.zip','w')
    for i,b in m.items(): y.writestr(i,b.replace(b'Training Academy',b'Big Training Academy') if i=='copia.txt' else b)
    y.close(); return d
for f in('vacia','con datos'): # solo la vieja
    d=solo_vieja(a); o=old(d); l=run(d,'list').stdout.splitlines(); assert len(l)==1
    if f=='vacia':
        wipe(d); assert run(d,'offer').stdout=='1 120 2\n'; assert run(d,'restore',V(d)+'/datos.zip').stdout=='0\n'; assert files(d)==A and old(d)==o
    assert run(d,'stale').stdout=='1\n' and run(d,'make').stdout=='0\n' and os.path.exists(Z(d)) and old(d)==o; assert len(run(d,'list').stdout.splitlines())==2
d=solo_vieja(a); o=old(d); wipe(d); assert run(d,'aside').stdout=='1\n' and run(d,'offer').stdout.split()[0]=='0' and old(d)==o; assert len(run(d,'list').stdout.splitlines())==1 # de cero: no se vuelve a ofrecer, pero sigue en la lista
d=solo_vieja(a); o=old(d); shutil.copy(V(d)+'/datos.zip',V(d)+'/datos-anterior.zip'); w=open(V(d)+'/datos.zip','rb').read(); open(V(d)+'/datos.zip','wb').write(w[:3000]+b'XX'+w[3002:]); wipe(d); assert run(d,'restore',V(d)+'/datos.zip').stdout=='0\n' and files(d)==A # la vieja estropeada: vale su anterior
d=new(a); wipe(d); assert not os.path.exists(V(d)) and run(d,'offer').stdout=='1 120 2\n' and run(d,'restore',Z(d)).stdout=='0\n' and files(d)==A # solo la nueva
for dn,quien in((20813,180),(20811,120)): # las dos: se ofrece la mas reciente, y se ven las dos
    d=solo_vieja(a); o=old(d); shutil.rmtree(D(d)); shutil.copytree(D(e),D(d)); assert run(d,'make','x',dn).stdout=='0\n'; wipe(d); assert run(d,'offer').stdout==f'1 {quien} 2\n',run(d,'offer').stdout; assert len(run(d,'list').stdout.splitlines())==2 and old(d)==o
d=solo_vieja(a); o=old(d); w=new(d); N=int(run(w,'make',cut=0).stderr.split('ESCRITURAS ')[1].split()[0]) # apagones en la primera copia nueva: la vieja, intacta
for k in range(1,N+1): x=new(d); run(x,'make',cut=k); assert old(x)==o; wipe(x); assert run(x,'offer').stdout=='1 120 2\n'; shutil.rmtree(x)
print('la vieja, la nueva y las dos: correcto')
g=new(); subprocess.run([f'{T}/cli',g,'fill','4850'],check=True); t0=time.time(); subprocess.run([f'{T}/cli',g,'make'],check=True); print('9700 series: %.2f s en el PC, %d KB'%(time.time()-t0,os.path.getsize(Z(g))//1024))
shutil.rmtree(T); print('copias: todo correcto')
