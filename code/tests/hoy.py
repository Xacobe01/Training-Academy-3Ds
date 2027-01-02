#!/usr/bin/env python3
"""hoy.py: el plan de un dia y los logros, con un apagon en cada escritura. Lo anterior no se pierde: o esta el plan de antes, o el nuevo."""
import os,subprocess,tempfile,shutil
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); T=tempfile.mkdtemp(); S=[f'{R}/source/{x}.c' for x in('logros','extras','bloques','rutinas','ejercicios','core','copias','textos')]
subprocess.run(['gcc','-w','-O1','-o',T+'/h',R+'/tests/test_hoy.c',*S,'-lm'],check=True); subprocess.run(['gcc','-w','-O2','-o',T+'/corte',R+'/tests/corte.c'],check=True)
b=T+'/b'; os.makedirs(b)
open(b+'/series.csv','w').write('fecha;entreno;ejercicio;serie;kg;reps;rir;pin inicio;pin medio;pin final;codigo;segundos;otro lado;mancuernas;barra\n2024-10-07;Uno;Press banca;1;40,00;8;2;;;;BA01;;;0;20,00\n')
H=lambda d:subprocess.run([T+'/h','ver',d],capture_output=True,text=True,check=True).stdout
H(b); day='# Training Academy 3DS: entrenos cambiados para un solo dia\n'+''.join(f'# dia 2024-10-{d:02d}\n# mancuernas=total\n[Uno]\nPress banca | barra | 4 | 8 | 2 |  | | BA01\n' for d in(6,7))
open(b+'/hoy.txt','w').write(day)
def snap(d): return {f:open(f'{d}/{f}','rb').read() for f in os.listdir(d) if os.path.isfile(f'{d}/{f}') and f!='hoy.txt' and not f.endswith(('.tmp','.bak'))}
H(b); old=H(b); base=snap(b); w=shutil.copytree(b,T+'/w'); subprocess.run([T+'/h','put',w],check=True,capture_output=True); new=H(w); assert old!=new,old
n=0; seen=set()
for cut in range(1,200):
    d=T+'/c'; shutil.rmtree(d,ignore_errors=True); shutil.copytree(b,d)
    r=subprocess.run([T+'/corte',str(cut),T+'/h','put',d],capture_output=True,text=True,env=dict(os.environ,PRUEBA_DIR=d)); got=H(d)
    assert got in(old,new),(cut,got); seen.add(got==new); assert {k:v for k,v in snap(d).items() if k in base}==base,cut; n+=1
    if int(r.stderr.split('ESCRITURAS')[-1].split()[0] if 'ESCRITURAS' in r.stderr else 0)<cut and 'ESCRITURAS' in r.stderr: break
assert seen=={True,False}; print(f'plan de un dia: {n} apagones, todo correcto')
