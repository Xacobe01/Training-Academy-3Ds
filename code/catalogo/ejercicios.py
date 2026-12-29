#!/usr/bin/env python3
"""Hace source/ejercicios.c desde catalogo.csv, fichas.csv y fichas-en.csv. Se ejecuta a mano cuando cambian."""
import csv,os
H=os.path.dirname(os.path.abspath(__file__))
R=lambda n:list(csv.DictReader(open(f'{H}/{n}',encoding='utf-8-sig'),delimiter=';'))
cat=R('catalogo.csv'); es={r['codigo']:r for r in R('fichas.csv')}; en={r['codigo']:r for r in R('fichas-en.csv')}
EQ=dict(barra='EQ_BAR',maquina='EQ_MACHINE',mancuernas='EQ_DUMBBELL',corporal='EQ_BODY',asistido='EQ_ASSIST',mancuerna='EQ_SINGLE',kettlebell='EQ_KETTLE',disco='EQ_PLATE')
GR={'Barra':'CG_FREE','Mancuernas':'CG_FREE','Kettlebell y disco':'CG_FREE','Máquina de placas':'CG_MACHINE','Polea':'CG_MACHINE','Máquina de discos':'CG_MACHINE','Máquina Smith':'CG_MACHINE','Peso corporal':'CG_BODY','Calistenia':'CG_CALIS'}
q=lambda s:'"'+s.replace('\\','\\\\').replace('"','\\"')+'"'
mus=[]
for r in cat:
    m=(es[r['codigo']]['musculo_principal'],en[r['codigo']]['musculo_principal'])
    if r['musculo'] not in [x[0] for x in mus]: mus.append((r['musculo'],None))
par={}
for r in cat:
    a,b=es[r['codigo']]['musculo_principal'],en[r['codigo']]['musculo_principal']
    if a==r['musculo']: par.setdefault(a,b)
falta=[m for m,_ in mus if m not in par]; assert not falta,falta
mus=sorted(par,key=lambda m:-sum(r['musculo']==m for r in cat))
o=['// Sale de catalogo/ejercicios.py: no se toca a mano.','#include "ejercicios.h"','const int nCat = %d, nMuscles = %d;'%(len(cat),len(mus)),'const char *const muscleName[][NLANG] = {'+', '.join('{%s, %s}'%(q(m),q(par[m])) for m in mus)+'};','const Card catalog[] = {']
for r in cat:
    a,b=es[r['codigo']],en[r['codigo']]; assert len(r['ejercicio'].encode())<48
    t=lambda k:'{%s, %s}'%(q(a[k]),q(b[k]))
    o.append('{"%s", %s, %s, %d, %s, %s, .name = {%s, %s}, .about = %s, .main = %s, .others = %s, .level = %s, .step = {%s, %s, %s}, .avoid = %s},'%(r['codigo'],EQ[r['tipo_app']],GR[r['grupo']],mus.index(r['musculo']),str(r['medida']=='tiempo').lower(),str(r['por_lado']=='si').lower(),q(r['ejercicio']),q(b['ejercicio']),t('descripcion'),t('musculo_principal'),t('musculos_secundarios'),t('nivel'),t('paso1'),t('paso2'),t('paso3'),t('evita')))
o.append('};')
hv={r['codigo']:r['nombre_hevy'] for r in R('nombres-hevy.csv')}; assert set(hv)=={r['codigo'] for r in cat}
o.append('const char *const hevyNames[] = { // como los llama Hevy; vacio, no lo tiene\n'+', '.join(q(hv[r['codigo']]) for r in cat)+'};')
open(f'{H}/../source/ejercicios.c','w').write('\n'.join(o)+'\n'); print(len(cat),'ejercicios',mus)
