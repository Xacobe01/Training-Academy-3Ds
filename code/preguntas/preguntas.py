#!/usr/bin/env python3
"""Hace source/preguntas.c desde preguntas.csv, gasto.csv y comedor.csv. Se ejecuta a mano cuando cambia."""
import csv, os
H = os.path.dirname(os.path.abspath(__file__))
rows = list(csv.DictReader(open(H + '/preguntas.csv', encoding='utf-8-sig'), delimiter=';'))
cat = {r['codigo'] for r in csv.DictReader(open(H + '/../catalogo/catalogo.csv', encoding='utf-8-sig'), delimiter=';')}
q = lambda s: '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'
o = ['// Sale de preguntas/preguntas.py: no se toca a mano.', '#include "preguntas.h"', f'const int nQuestions = {len(rows)};', 'const Question questions[] = {']
seen = set()
for r in rows:
    assert r['id'] not in seen and len(r['id']) < 16, r['id']
    seen.add(r['id'])
    ops = r['opciones_es'].split()
    if r['juego'] == 'mito': assert r['respuesta'] in ('verdad', 'mito'), r['id']
    else:
        assert len(ops) == 4 and ops[3] == r['respuesta'] and not set(ops) - cat, r['id']
    o.append(f"    {{{q(r['id'])}, {'Q_MYTH' if r['juego'] == 'mito' else 'Q_ODD'}, {r['nivel']}, {'true' if r['respuesta'] == 'verdad' else 'false'}, "
             f"{{{q(r['es'])}, {q(r['en'])}}}, {{{q(r['porque_es'])}, {q(r['porque_en'])}}}, {{{', '.join(map(q, ops)) or 'NULL'}}}}},")
o.append('};')
burn = list(csv.DictReader(open(H + '/gasto.csv', encoding='utf-8-sig'), delimiter=';'))
o += [f'const int nBurns = {len(burn)};', 'const Burn burns[] = {']
for r in burn: o.append(f"    {{{'true' if r['tipo'] == 'organo' else 'false'}, {round(float(r['valor'].replace(',', '.')) * 10)}, {{{q(r['es'])}, {q(r['en'])}}}}},")
food = list(csv.DictReader(open(H + '/comedor.csv', encoding='utf-8-sig'), delimiter=';'))
o += ['};', f'const int nFoods = {len(food)};', 'const Food foods[] = {']
for r in food: o.append(f"    {{{'PHGF'.index(r['bandeja'])}, {'PHGF'.index(r['tambien_vale']) if r['tambien_vale'] else -1}, {{{q(r['es'])}, {q(r['en'])}}}}},")
o.append('};\n')
open(H + '/../source/preguntas.c', 'w', encoding='utf-8').write('\n'.join(o))
print(len(rows), 'preguntas')
