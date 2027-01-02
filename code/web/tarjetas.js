// Dibuja las tarjetas en el movil, 1080x1350, con lo que manda la consola: L, los textos; S, la semana; D, cada dia. Sin color se entiende igual: flechas, palabras, barras huecas y casillas.
const W=1080,H=1350,M=56,INK='#5c282e',SOFT='#7a4a2c',BG='#fff9e6',SUN='#ffe03c',LINE='#d49e48',LEAF='#2e8a4c',HOT='#c23810',TR='#eed89c';
function card(draw){const c=document.createElement('canvas');c.width=W;c.height=H;const g=c.getContext('2d');g.fillStyle=BG;g.fillRect(0,0,W,H);g.textBaseline='alphabetic';draw(g);T(g,'Training Academy 3DS',W-M,H-24,32,{a:'right',b:0,c:SOFT});return c}
function T(g,s,x,y,z,o={}){let q=z;const w=o.w||1e4,f=o.b===0?500:700;do{g.font=f+' '+q+'px Fredoka';q-=1}while(g.measureText(s).width>w&&q>30);while(g.measureText(s).width>w&&s.length>2)s=s.slice(0,-2)+'…';g.fillStyle=o.c||INK;g.textAlign=o.a||'left';g.fillText(s,x,y);return g.measureText(s).width}
function P(g,s,x,y,z,w,lh){g.font='500 '+z+'px Fredoka';let l='';for(const p of s.split(' ')){if(l&&g.measureText(l+' '+p).width>w){T(g,l,x,y,z,{b:0});y+=lh;l=p}else l=l?l+' '+p:p}T(g,l,x,y,z,{b:0});return y}
function box(g,x,y,w,h,r,f,l,t=5){g.beginPath();g.roundRect(x,y,w,h,r);if(f){g.fillStyle=f;g.fill()}if(l){g.strokeStyle=l;g.lineWidth=t;g.stroke()}}
function arrow(g,x,y,s,z){g.beginPath();if(s>0){g.moveTo(x,y);g.lineTo(x+z,y);g.lineTo(x+z/2,y-z*.85)}else{g.moveTo(x,y-z*.85);g.lineTo(x+z,y-z*.85);g.lineTo(x+z/2,y)}g.closePath();g.fillStyle=s>0?LEAF:HOT;g.fill()}
function hollow(g,x,y,w,h){g.fillStyle='#fff';g.fillRect(x,y,w,h);g.strokeStyle=INK;g.lineWidth=5;g.strokeRect(x+2.5,y+2.5,w-5,h-5)}
function head(g,big,small,right){g.fillStyle=SUN;g.fillRect(0,0,W,178);g.fillStyle=INK;g.fillRect(0,178,W,7);const r=right?T(g,right,W-M,88,60,{a:'right'}):0;T(g,big,M,88,72,{w:W-2*M-r-30});T(g,small,M,148,44,{b:0,w:W-2*M})}
function resumen(){return card(g=>{
 head(g,L.semana,S.quien+' · '+S.fechas);let y=204;
 [[S.dias,S.dias==1?L.dia:L.dias],[S.tiempo,L.total],[S.series,L.series]].forEach((q,i)=>{const w=312,x=M+i*(w+16);box(g,x,y,w,168,22,'#fff',LINE);T(g,String(q[0]),x+w/2,y+72,76,{a:'center',w:w-30});T(g,q[1],x+w/2,y+113,40,{a:'center'});T(g,S.media[i],x+w/2,y+152,36,{a:'center',b:0,c:SOFT,w:w-20})});
 y+=226;T(g,L.mus,M,y,50);T(g,L.solo,W-M,y,36,{a:'right',b:0,c:SOFT});
 if(S.mus.some(q=>q[2])){y+=48;g.fillStyle=INK;g.fillRect(M,y-26,46,28);const w=T(g,L.ent,M+60,y,36,{b:0});hollow(g,M+100+w,y-26,46,28);T(g,L.dur,M+160+w,y,36,{b:0})}
 y+=16;
 const m=S.mus.slice(0,14),k=Math.ceil(m.length/2),mx=Math.max(1,...m.map(q=>q[1]+q[2]));
 m.forEach((q,i)=>{const x=M+(i>=k?500:0),yy=y+(i%k)*49,a=q[1]&&Math.max(10,170*q[1]/mx),b=q[2]&&Math.max(14,170*q[2]/mx);T(g,q[0],x,yy+42,40,{b:0,w:196});g.fillStyle=INK;g.fillRect(x+206,yy+13,a,32);if(b)hollow(g,x+206+a-(a?5:0),yy+13,b,32);T(g,q[2]?(q[1]||'')+'+'+q[2]:String(q[1]),x+216+a+b,yy+43,40)});
 y+=k*49+12;if(S.ademas){T(g,S.ademas,M,y+34,36,{b:0,c:SOFT,w:W-2*M});y+=46}
 y+=48;
 if(!S.compara){T(g,L.sin1,M,y,48);y=P(g,L.aun,M,y+50,40,W-2*M,46)+16}
 else if(!S.cambios.length){T(g,L.cambios,M,y,48);y+=50;T(g,L.todo,M,y,40,{b:0});y+=16}
 else{T(g,L.cambios,M,y,48);if(S.mas)T(g,S.mas,W-M,y,36,{a:'right',b:0,c:SOFT});y+=4;S.cambios.forEach(q=>{y+=48;arrow(g,M,y-3,q[0],30);const r=T(g,q[2],W-M,y,40,{a:'right'});T(g,q[1],M+46,y,40,{b:0,w:W-2*M-r-70})});y+=16}
 if(S.falta.length){y+=46;T(g,L.falta,M,y,48);y+=2;S.falta.forEach(t=>{y+=46;T(g,t,M,y,40,{b:0,w:W-2*M})});y+=12}
 if(S.aparte){y+=48;T(g,L.aparte,M,y,48);y+=46;T(g,S.aparte,M,y,40,{b:0,w:W-2*M})}
})}
function foot(g,D){T(g,D.pie0,M,H-84,34,{b:0,c:SOFT,w:W-2*M});T(g,D.pie1,M,H-28,34,{b:0,c:SOFT,w:640})}
function dia(D){return card(g=>{
 head(g,D.rutina,D.dia,D.min);const n=D.ej.length,top=D.mas?262:190,h=Math.min(178,(H-top-140)/n);let y=top;if(D.mas){g.fillStyle=TR;g.fillRect(0,185,W,72);T(g,D.mas,M,235,42,{w:W-2*M})}
 D.ej.forEach((e,i)=>{if(i){g.fillStyle=TR;g.fillRect(M,y,W-2*M,4)}const c=y+h/2-(e.nota?22:0);const s=e.s;let r=0;
  if(s===null)r=T(g,L.nada,W-M,c-10,38,{a:'right',b:0,c:SOFT});else if(!s)r=T(g,L.igual,W-M,c-10,40,{a:'right',b:0,c:SOFT});else{r=T(g,(s>0?L.sube:L.baja)+' '+e.d,W-M,c-10,40,{a:'right',c:s>0?LEAF:HOT});arrow(g,W-M-r-42,c-12,s,30);r+=42}
  T(g,e.n,M,c-10,46,{w:W-2*M-r-24});let q=0;if(e.f)q=T(g,e.f,W-M,c+44,40,{a:'right'});T(g,e.r.join('  ·  '),M,c+44,46,{b:0,w:W-2*M-q-24});if(e.nota)T(g,L.nota+': '+e.nota,M,c+88,38,{b:0,c:SOFT,w:W-2*M});y+=h});
 foot(g,D)})}
function bloques(D){return card(g=>{
 head(g,D.rutina,D.dia,D.min);let y=212,h=256;if(D.mas){g.fillStyle=TR;g.fillRect(0,185,W,72);T(g,D.mas,M,235,42,{w:W-2*M});y=274;h=242}
 D.bl.forEach((b,i)=>{if(i){g.fillStyle=TR;g.fillRect(M,y-6,W-2*M,4)}
  const s=b.nota?12:0;T(g,b.n,M,y+50-s/2,48,{w:W-2*M});T(g,b.p?b.f+': '+b.p:b.f,M,y+100-s,40,{b:0,w:W-2*M});
  const z=Math.min(54,(W-2*M)/b.de-8);for(let k=0;k<b.de;k++){const x=M+k*(z+8),bad=b.mal.includes(k+1),e=Math.min(1,z/46);box(g,x,y+120-s-4*!!s,z,46,8,bad?'#fff':INK,INK,4);g.lineCap='round';g.lineWidth=7*e;g.strokeStyle=bad?HOT:'#fff';g.beginPath();const u=x+z/2,v=y+143-s-4*!!s;if(bad){g.moveTo(u-11*e,v-11);g.lineTo(u+11*e,v+11);g.moveTo(u+11*e,v-11);g.lineTo(u-11*e,v+11)}else{g.moveTo(u-12*e,v);g.lineTo(u-3*e,v+9);g.lineTo(u+13*e,v-10)}g.stroke()}
  const v=y+(b.de?218:160)-s*2,w=T(g,b.h,M,v,46);T(g,b.r,M+w+24,v,38,{b:0,c:SOFT,w:W-2*M-w-24});if(b.nota)T(g,L.nota+': '+b.nota,M,v+36,34,{b:0,c:SOFT,w:W-2*M});y+=h});
 foot(g,D)})}
