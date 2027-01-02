#!/usr/bin/env python3
"""pesos.py: los pesos propios con un apagon en cada escritura: quedan los de antes o los nuevos, y lo demas no se toca."""
import os,subprocess,tempfile,shutil
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); T=tempfile.mkdtemp(); S=[f'{R}/source/{x}.c' for x in('logros','extras','bloques','rutinas','ejercicios','core','copias','textos')]
subprocess.run(['gcc','-w','-O1','-o',T+'/h',R+'/tests/test_pesos.c',*S,'-lm'],check=True); subprocess.run(['gcc','-w','-O2','-o',T+'/corte',R+'/tests/corte.c'],check=True)
b=T+'/b'; os.makedirs(b)
open(b+'/series.csv','w').write('fecha;entreno;ejercicio;serie;kg;reps;rir;pin inicio;pin medio;pin final;codigo;segundos;otro lado;mancuernas;barra\n2024-10-07;Uno;Press banca;1;40,00;8;2;;;;BA01;;;0;20,00\n')
open(b+'/pesos.txt','w').write('# mia\nmancuernas | 11,5 13\n')
H=lambda d:subprocess.run([T+'/h','ver',d],capture_output=True,text=True,check=True).stdout
def snap(d): return {f:open(f'{d}/{f}','rb').read() for f in os.listdir(d) if os.path.isfile(f'{d}/{f}') and f!='pesos.txt' and not f.endswith(('.tmp','.bak'))}
old=H(b); base=snap(b); w=shutil.copytree(b,T+'/w'); subprocess.run([T+'/h','put',w],check=True); new=H(w); assert old=='2 0 1\n' and new=='1 1 1\n',(old,new)
seen=set(); n=0
for cut in range(1,200):
    d=T+'/c'; shutil.rmtree(d,ignore_errors=True); shutil.copytree(b,d)
    r=subprocess.run([T+'/corte',str(cut),T+'/h','put',d],capture_output=True,text=True,env=dict(os.environ,PRUEBA_DIR=d)); got=H(d); seen.add(got)
    assert got in(old,new,'2 1 1\n'),(cut,got); assert {k:v for k,v in snap(d).items() if k in base}==base,cut; n+=1
    if 'ESCRITURAS' in r.stderr and int(r.stderr.split('ESCRITURAS')[-1].split()[0])<cut: break
assert {old,new}<=seen,seen; print(f'pesos propios: {n} apagones, todo correcto')
