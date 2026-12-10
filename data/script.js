'use strict';
// Supervision uniquement : aucune commande ni simulation envoyee au serveur.
const $ = id => document.getElementById(id);
const directions = ['Ouest', 'Nord', 'Est', 'Sud'];
const signals = [
  {dir:'Nord', cls:'n', feu:2, nom:'C', arrow:false},
  {dir:'Sud', cls:'s', feu:2, nom:'C', arrow:false},
  {dir:'Ouest', cls:'w', feu:0, nom:'A', arrow:true},
  {dir:'Est', cls:'e', feu:1, nom:'B', arrow:true}
];
const signalNodes = signals.map(s => {
  const el = document.createElement('div'); el.className = `signal ${s.cls}`;
  el.innerHTML = `<b>${s.dir} · ${s.nom}</b><div class="lamps"><i class="lamp red"></i><i class="lamp yellow"></i><i class="lamp green"></i>${s.arrow?'<i class="lamp arrow">↰</i>':''}</div><small>—</small>`;
  $('map').append(el); return el;
});
const walks = directions.map((dir,i) => {
  const el = document.createElement('div'); el.className='walk';
  el.innerHTML = `<div class="lamps"><i class="lamp red"></i><i class="lamp green"></i></div><div><b>${dir} · PA${i+4}</b><small>—</small></div>`;
  $('walks').append(el); return el;
});
const requests = Array.from({length:8},(_,i) => {
  const el = document.createElement('div'); el.className='request';
  el.innerHTML = `<span class="port"><i class="dot"></i>PB${i}</span><b>${directions[i%4]}</b><small>—</small>`;
  $(i<4?'vehicles':'pedestrians').append(el); return el;
});
const phaseNames = ['Virage à gauche Ouest–Est','Vert Ouest–Est','Jaune Ouest–Est','Tout rouge','Vert Nord–Sud','Jaune Nord–Sud','Tout rouge'];
function lamps(el, bits) {
  el.querySelectorAll('.lamp').forEach((lamp,i) => lamp.classList.toggle('on',!!(bits & (1<<i))));
}
function validate(s) {
  const integer=(n,min,max)=>Number.isInteger(n)&&n>=min&&n<=max;
  return s && ['normal','conflit','urgence','degagement'].includes(s.mode) &&
    ['watchdog','entreeConflit','entreeUrgence','resetRecent'].every(k=>typeof s[k]==='boolean') && integer(s.phase,0,6) && Number.isFinite(s.resteMs) && s.resteMs>=0 &&
    Array.isArray(s.feux) && s.feux.length===3 && s.feux.every(n=>[0,1,2,4,8].includes(n)) &&
    integer(s.pietons,0,15) && integer(s.clignotants,0,15) && integer(s.demandes,0,255) &&
    integer(s.signauxRecus,0,255) && integer(s.dernierMasque,0,255) &&
    Array.isArray(s.agesMs) && s.agesMs.length===8 && s.agesMs.every(n=>Number.isFinite(n)&&n>=0);
}
function render(s) {
  if (!validate(s)) throw new Error('État incomplet');
  $('connection').className='connection ok'; $('connection').textContent='● ESP32 connecté';
  const modeText = {normal:'Normal',conflit:'Conflit · rouge clignotant',urgence:'Urgence · tout rouge',degagement:'Dégagement · tout rouge'};
  const setStatus = (id,text,style='') => {$(id).textContent=text;$(id).className=style;};
  setStatus('mode',modeText[s.mode],s.mode==='conflit'?'alert':s.mode==='normal'?'good':'warn');
  setStatus('conflict',s.entreeConflit?'Signal actif':s.mode==='conflit'?'Conflit mémorisé':'Repos',s.mode==='conflit'?'alert':'');
  setStatus('emergency',s.entreeUrgence?'Signal actif':'Repos',s.entreeUrgence?'warn':'');
  setStatus('reset',s.resetRecent?'Signal reçu !':'En attente',s.resetRecent?'good':'');
  setStatus('watchdog',s.watchdog?'Tâche inscrite · 5 s':'Non confirmé',s.watchdog?'good':'warn');
  $('phase').textContent=s.mode==='conflit'?'Séquence arrêtée':s.mode==='urgence'?'Pause · '+phaseNames[s.phase]:s.mode==='degagement'?'Tout rouge':phaseNames[s.phase];
  $('remaining').textContent=s.mode==='conflit'?'—':`${Math.ceil(s.resteMs/1000)} s${s.mode==='urgence'?' (pause)':''}`;
  $('last').textContent=Array.from({length:8},(_,i)=>i).filter(i=>s.dernierMasque&(1<<i)).map(i=>`PB${i} · ${directions[i%4]} (${i<4?'véh.':'piéton'})`).join(' / ') || 'Aucun';
  signalNodes.forEach((el,i) => {
    const bits=s.feux[signals[i].feu]; lamps(el,bits);
    el.querySelector('small').textContent=s.mode==='conflit'?'Rouge clignotant':(({0:'Éteint',1:'Rouge',2:'Jaune',4:'Vert',8:'Virage gauche'})[bits] || '—');
  });
  walks.forEach((el,i) => {
    const green=!!(s.pietons&(1<<i)), blink=!!(s.clignotants&(1<<i));
    lamps(el,green?2:1); el.querySelector('small').textContent=blink?'Fin de traversée':green?'Traversée':'Arrêt';
  });
  requests.forEach((el,i) => {
    const seen=!!(s.signauxRecus&(1<<i)), pending=!!(s.demandes&(1<<i)), recent=seen && s.agesMs[i]<3000;
    el.classList.toggle('recent',recent); el.classList.toggle('pending',pending);
    const age=seen?Math.floor(s.agesMs[i]/1000):0;
    el.querySelector('small').textContent=(recent?'Signal reçu !':pending?'Demande mémorisée':seen?`Dernier signal : il y a ${age} s`:'Aucun signal')+(recent&&pending?' · en attente':'');
  });
  $('notice').textContent='Données en direct : états commandés, non mesurés sur les DELs. Dernière actualisation à '+new Date().toLocaleTimeString('fr-CA')+'.';
}
function unavailable(text) {
  $('connection').className='connection bad'; $('connection').textContent='Hors connexion';
  for(const id of ['phase','remaining','last','mode','conflict','emergency','reset','watchdog']) {$(id).textContent='—';$(id).className='';}
  [...signalNodes,...walks].forEach(el=>{lamps(el,0);el.querySelector('small').textContent='Inconnu';});
  requests.forEach(el=>{el.classList.remove('recent','pending');el.querySelector('small').textContent='Inconnu';});
  $('notice').textContent=text;
}
async function poll() {
  const controller=new AbortController(); const timeout=setTimeout(()=>controller.abort(),1200);
  try {
    const r=await fetch('/api/etat',{cache:'no-store',signal:controller.signal});
    if(!r.ok) throw new Error('ESP32 indisponible');
    render(await r.json());
  } catch(e) { unavailable('Aucune donnée récente. Vérifie la connexion Wi-Fi ATR-Feux et le programme ESP32.'); }
  finally {clearTimeout(timeout);setTimeout(poll,150);}
}
if(location.protocol==='file:') unavailable('Aperçu local uniquement. Pour afficher les vrais états, connecte-toi au Wi-Fi ATR-Feux puis ouvre http://192.168.4.1.');
else poll();
