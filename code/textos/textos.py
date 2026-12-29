# Hace source/textos.h y source/textos.c desde textos.csv. Uso: python3 textos/textos.py
import csv, os, re, sys
D = os.path.dirname(os.path.abspath(__file__))
rows = list(csv.DictReader(open(D + '/textos.csv', encoding='utf-8-sig'), delimiter=';'))
FMT = re.compile(r'%[-+0-9.*]*[a-zA-Z%]')
bad = []
seen = set()
for r in rows:
    if r['clave'] in seen: bad.append(r['clave'] + ': repetida')
    seen.add(r['clave'])
    if r['archivo'] not in ('frases.h', 'descanso.h') and FMT.findall(r['es']) != FMT.findall(r['en']): bad.append(f"{r['clave']}: distinto formato: {r['es']} / {r['en']}")
    if not r['es'].strip() or not r['en'].strip(): bad.append(r['clave'] + ': vacía')
if bad: sys.exit('\n'.join(bad))
def c(s): return '"' + s.replace('"', '\\"') + '"'
note = '// Lo escribe textos/textos.py desde textos/textos.csv. No cambiar a mano.\n'
# las frases sueltas van en grupos: FRASE_CHISTE_01, 02... se eligen con TX_FRASE_CHISTE_01 + i
groups = {}
for r in rows:
    m = re.fullmatch(r'(.+)_(\d\d)', r['clave'])
    if m and r['archivo'] in ('frases.h', 'descanso.h', 'momentos.h'): groups.setdefault(m[1], []).append(r['clave'])
for g, ks in groups.items():
    if ks != [f'{g}_{i + 1:02}' for i in range(len(ks))]: sys.exit(g + ': números sueltos o sin orden')
order = [r for r in rows if r['clave'] not in {k for ks in groups.values() for k in ks}]
by = {r['clave']: r for r in rows}
for ks in groups.values(): order += [by[k] for k in ks]
with open(D + '/../source/textos.h', 'w', encoding='utf-8') as f:
    f.write(note + '''#pragma once

typedef enum { ES, EN, NLANG } Lang;
extern Lang lang;
typedef enum {
''')
    for r in order: f.write(f"    TX_{r['clave']},\n")
    f.write('    NTEXT\n} Text;\n\n')
    for g, ks in groups.items(): f.write(f'#define N_{g} {len(ks)} // de TX_{ks[0]} en adelante\n')
    f.write('''
extern const char *const TEXTS[NTEXT][NLANG];
#define T(t) (TEXTS[t][lang])
#define TN(t, n) T((n) == 1 ? t##_1 : t##_N) // singular o plural
''')
with open(D + '/../source/textos.c', 'w', encoding='utf-8') as f:
    f.write(note + '#include "textos.h"\n\nLang lang = ES;\nconst char *const TEXTS[NTEXT][NLANG] = {\n')
    for r in order: f.write(f"    [TX_{r['clave']}] = {{{c(r['es'])}, {c(r['en'])}}},\n")
    f.write('};\n')
print(len(order), 'textos;', ', '.join(f'{g} {len(k)}' for g, k in groups.items()))
