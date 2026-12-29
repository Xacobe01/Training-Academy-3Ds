# Junta la pagina de las tarjetas con su letra: python3 web/hacer.py, y sale romfs/tarjetas.html
import base64, os
D = os.path.dirname(os.path.abspath(__file__))
F = ''.join(f"@font-face{{font-family:Fredoka;font-weight:{w};src:url(data:font/woff2;base64,{base64.b64encode(open(f'{D}/{n}.woff2', 'rb').read()).decode()})}}" for w, n in ((500, 'Media'), (700, 'Negrita')))
JS = open(D + '/tarjetas.js', encoding='utf-8').read()
open(D + '/../romfs/tarjetas.html', 'w', encoding='utf-8').write(f'''<!doctype html><html lang=es><meta charset=utf-8><meta name=viewport content="width=device-width"><title>Training Academy 3DS</title><style>{F}
body{{font:500 18px Fredoka,system-ui;background:#fff6d6;color:#5c282e;margin:0}}header{{background:#ffa81c;border-bottom:4px solid #a85c10;padding:14px 18px;font-weight:700;font-size:23px;color:#4a1c22}}main{{padding:4px 18px 30px;max-width:26em;margin:auto}}
p{{line-height:1.35;margin:14px 0}}section{{margin:22px 0 30px}}img{{width:100%;display:block;border:3px solid #d49e48;border-radius:14px;box-sizing:border-box}}h2{{font-size:20px;margin:0 0 8px}}
a{{display:block;text-align:center;background:#ffe03c;color:#a82c0c;border:3px solid #e27c10;box-shadow:3px 4px 0 #946838;font-weight:700;font-size:20px;padding:13px;border-radius:14px;margin:12px 3px 0 0;text-decoration:none}}small{{font-size:15px;color:#7a4a2c}}</style>
<header></header><main><p><b></b> <span></span><div id=t></div><small></small></main>
<script src=/semana.js></script><script>{JS}
const $=q=>document.querySelector(q);$('header').textContent=L.titulo;$('b').textContent=S.fechas[0].toUpperCase()+S.fechas.slice(1)+'.';$('span').textContent=L.intro;$('small').textContent=L.pie;
document.fonts.load('700 40px Fredoka').then(()=>document.fonts.load('500 40px Fredoka')).then(()=>{{[[L.resumen,resumen()],...D.map(d=>[d.dia,d.bl?bloques(d):dia(d)])].forEach(([n,c],i)=>{{const s=document.createElement('section'),u=c.toDataURL('image/png'),h=document.createElement('h2'),m=new Image,a=document.createElement('a');h.textContent=n;m.src=u;a.download=`semana-${{i}}.png`;a.href=u;a.textContent=L.guardar;s.append(h,m,a);$('#t').append(s)}});document.body.dataset.ok=1}})</script>''')
