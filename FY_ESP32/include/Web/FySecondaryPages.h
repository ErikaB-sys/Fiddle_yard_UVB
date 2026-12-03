#pragma once
/** @file FySecondaryPages.h
 *  @brief FY-Parameterverwaltung und vorlaeufige FY-Info-Seite (#195).
 *  @note Eigene NVM-Bereiche; STOP und Motor-Fahrbedienung bleiben erhalten.
 */
#include <Arduino.h>
static const char FY_PARAMETERS_PAGE[] PROGMEM = R"FYPARAM(<!doctype html>
<html lang="de">
<head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>FY UVB · Parameter</title>
<style>
:root{color-scheme:dark;--panel:#152b3a;--edge:#426174;--muted:#a9c1cd;--text:#edf5fa}
*{box-sizing:border-box}
body{margin:0;background:linear-gradient(150deg,#122b3b,#091722);color:var(--text);font:16px/1.5 system-ui,-apple-system,Segoe UI,sans-serif}
.fy-nav{display:flex;align-items:center;gap:5px;flex-wrap:wrap;max-width:1190px;margin:0 auto;padding:12px 20px 2px}
.fy-nav a{display:inline-block;padding:9px 15px;border:1px solid transparent;border-radius:8px;color:#b9d1df;text-decoration:none;font-size:14px;font-weight:650}
.fy-nav a:hover,.fy-nav a:focus-visible{background:#234b5f;border-color:#41697a;color:#fff}
.fy-nav a[aria-current="page"]{background:#1b5367;border-color:#3a8196;color:#edfaff}
main{max-width:1190px;margin:0 auto;padding:22px 20px 45px}
h1{font-size:clamp(23px,3vw,33px);margin:0 0 6px}
h2{font-size:23px;margin:0}
h3{font-size:18px;margin:0}
p{margin:7px 0;color:var(--muted)}
section{background:var(--panel);border:1px solid var(--edge);border-radius:11px;padding:17px 18px;margin:16px 0}
.category{font-weight:750;margin:26px 0 10px;color:#dcf7ff}
.table-scroll{overflow-x:auto;margin-top:12px}
table{width:100%;border-collapse:collapse;min-width:720px}
th,td{text-align:left;padding:9px 12px;border-bottom:1px solid #335368;vertical-align:middle}
th{font-size:13px;font-weight:700;color:#c5dbe5;text-transform:uppercase;letter-spacing:.035em}
tr:last-child td{border-bottom:0}
td:first-child{width:28%;font-weight:550}
td:nth-child(2){width:15%}
td:nth-child(3){width:19%}
td:nth-child(4){width:23%}
td:nth-child(5){width:15%}
.current{font-variant-numeric:tabular-nums;font-weight:700;color:#e3f7ff}
input[type=text]{font:inherit;width:100%;max-width:155px;padding:9px 11px;background:#0d2432;border:1px solid #678597;border-radius:7px;color:var(--text);font-variant-numeric:tabular-nums}
input:focus-visible{outline:2px solid #64d5e7;outline-offset:1px}
input.changed{background:#55441c;border-color:#e4c371;color:#fff4d5}
input.invalid{background:#5c282b;border-color:#ff8c90;color:#fff2f2}
input:disabled{opacity:.55}
.range{font-size:13px;color:var(--muted)}
.state{font-size:13px;color:var(--muted)}
.state.changed{color:#ffe09a}
.state.invalid{color:#ffaaaa}
.actions{display:flex;flex-wrap:wrap;gap:12px;align-items:center;justify-content:flex-end;margin:22px 0 10px}
button{font:inherit;font-weight:650;padding:11px 20px;border-radius:8px;border:1px solid #6c8c9c;background:#234657;color:var(--text);cursor:pointer}
button.primary{background:#15768e;border-color:#56c5d5}
button:disabled{opacity:.4;cursor:default}
#notice{min-height:45px;padding:10px 12px;border:1px solid var(--edge);border-radius:8px;background:#112836;white-space:pre-wrap}
#notice.warn{border-color:#bca16f;color:#ffe1a9}
#notice.bad{border-color:#c8787b;color:#ffc2c4}
#notice.good{border-color:#66a78b;color:#c0f6dc}
.small{font-size:13px}
@media(max-width:650px){.fy-nav{padding:10px 10px 2px;gap:3px}.fy-nav a{padding:8px 10px;font-size:13px}main{padding:14px 10px}section{padding:14px 11px}h2{font-size:21px}}
</style></head>
<body>
<nav class="fy-nav" aria-label="Hauptnavigation">
<a href="/">Bedienung</a><a href="/diagnostics">Diagnose</a><a href="/parameters" aria-current="page">Parameter</a>
<a href="/network">Netzwerk</a><a href="/info">Info</a>
</nav>
<main>
<h1>FY UVB · Parameter</h1>
<p>Aktuelle Werte direkt von Muninn. Neue Werte zunächst nur im Browser; erst „Speichern“ übernimmt sie.</p>
<div id="sections"></div>
<div class="actions">
<button id="reload" type="button">Abbrechen</button>
<button id="save" class="primary" type="button" disabled>Speichern</button>
</div>
<div id="notice" role="status" aria-live="polite">Lade Parameter vom FY …</div>
<p class="small">Ändern nur im Stillstand und mit REMOTE-Bedienhoheit aus diesem Browser. Diese unter „Bedienung“ übernehmen. Gespeicherte Fahr- oder Referenzparameter können einen neuen Referenzlauf erforderlich machen.</p>
<p class="small">Die NVM-Bereiche Gleise, Fahren und Referenz werden einzeln gespeichert. Bei Fehlern können bereits einzelne Werte übernommen sein. Kein automatischer Restore und keine Veränderung von WLAN-Daten.</p>
</main>
<script>
'use strict';
const groups=[
 {category:'Gleispositionen',title:'Brückengleise BG1–BG5',note:'Positionen in Motorschritten; am linken Endanschlag liegt die Referenzkoordinate 1000.',rows:[
  {id:48,name:'BG1 · Position',unit:'1/8-Schritt',min:1001,max:16777214,area:1},
  {id:49,name:'BG2 · Position',unit:'1/8-Schritt',min:1001,max:16777214,area:1},
  {id:50,name:'BG3 · Position',unit:'1/8-Schritt',min:1001,max:16777214,area:1},
  {id:51,name:'BG4 · Position',unit:'1/8-Schritt',min:1001,max:16777214,area:1},
  {id:52,name:'BG5 · Position',unit:'1/8-Schritt',min:1001,max:16777214,area:1}]},
 {category:'Fahren',title:'Geschwindigkeiten',note:'Fahrgeschwindigkeiten in STEP-Impulsen pro Sekunde.',rows:[
  {id:1,name:'V_MIN · Anfangsgeschwindigkeit',unit:'Schritte/s',min:40,max:800,area:2},
  {id:2,name:'V_MAX · Maximalgeschwindigkeit',unit:'Schritte/s',min:40,max:1500,area:2},
  {id:3,name:'V_POS · Positionieren',unit:'Schritte/s',min:40,max:800,area:2}]},
 {category:'Fahren',title:'Beschleunigung und Bremsung',note:'Änderung des Timer-Reloadwerts pro Rampenstufe (größerer Zahlenwert bedeutet stärkere Änderung).',rows:[
  {id:6,name:'ACC1 · Beschleunigung außen',unit:'Timer-Ticks',min:1,max:64,area:2},
  {id:7,name:'ACC2 · Beschleunigung innen',unit:'Timer-Ticks',min:1,max:64,area:2},
  {id:8,name:'BRE1 · Bremsung innen',unit:'Timer-Ticks',min:1,max:64,area:2},
  {id:9,name:'BRE2 · Bremsung außen',unit:'Timer-Ticks',min:1,max:64,area:2}]},
 {category:'Fahren',title:'Rampenintervalle',note:'Anzahl Motorschritte zwischen zwei Beschleunigungs- bzw. Bremsänderungen.',rows:[
  {id:10,name:'A1_ST · Intervall ACC1',unit:'Schritte',min:1,max:128,area:2},
  {id:11,name:'A2_ST · Intervall ACC2',unit:'Schritte',min:1,max:128,area:2},
  {id:12,name:'B1_ST · Intervall BRE1',unit:'Schritte',min:1,max:128,area:2},
  {id:13,name:'B2_ST · Intervall BRE2',unit:'Schritte',min:1,max:128,area:2}]},
 {category:'Fahren',title:'Profillängen',note:'Maximale Länge der einzelnen Rampenphasen.',rows:[
  {id:14,name:'A1_LEN · Länge ACC1',unit:'Schritte',min:0,max:65535,area:2},
  {id:15,name:'A2_LEN · Länge ACC2',unit:'Schritte',min:0,max:65535,area:2},
  {id:16,name:'B1_LEN · Länge BRE1',unit:'Schritte',min:0,max:65535,area:2},
  {id:17,name:'B2_LEN · Länge BRE2',unit:'Schritte',min:0,max:65535,area:2}]},
 {category:'Fahren',title:'Mindeststrecken',note:'Reservierte Bereiche für kurze Fahrwege und konstante Fahrt.',rows:[
  {id:18,name:'POSI_MIN · Positionierabschnitt',unit:'Schritte',min:0,max:65535,area:2},
  {id:19,name:'KONST_MIN · Konstantabschnitt',unit:'Schritte',min:0,max:65535,area:2}]},
 {category:'Referenzieren',title:'Referenzgeschwindigkeiten',note:'Vier reale Phasen: bisherige Werkseinstellungen 80, 160, 200 und 300 Schritte/s.',rows:[
  {id:4,name:'V_REF_MIN · Langsame Sensorfahrt',unit:'Schritte/s',min:40,max:800,area:3},
  {id:20,name:'V_REF_SEEK · Erste Endschaltersuche',unit:'Schritte/s',min:40,max:800,area:3},
  {id:21,name:'V_REF_APPROACH · Grobannäherung',unit:'Schritte/s',min:40,max:800,area:3},
  {id:5,name:'V_REF · Schnelle Gegenfahrt',unit:'Schritte/s',min:40,max:800,area:3}]},
 {category:'Referenzieren',title:'Kalibrierdaten',note:'Gemessene Positionen der langen Referenzfahrt; diese Werte sind absichtlich nicht editierbar.',rows:[
  {id:32,name:'POS_LSR · Endlage',unit:'1/8-Schritt',readOnly:true},
  {id:33,name:'POS_REF_A · Fahnenflanke A',unit:'1/8-Schritt',readOnly:true},
  {id:34,name:'POS_REF_B · Fahnenflanke B',unit:'1/8-Schritt',readOnly:true}]}
];
const $=id=>document.getElementById(id);
const editable=groups.flatMap(g=>g.rows).filter(d=>!d.readOnly);
const all=groups.flatMap(g=>g.rows);
const inputs=new Map(),actuals=new Map(),states=new Map();
let baseline={},snapshot=null,token='',saving=false,reloadNeeded=false,heartbeatPending=false;
try{token=sessionStorage.getItem('fy_owner_token')||'';}catch(e){}
function node(tag,parent,cls,value){
 const e=document.createElement(tag);if(cls)e.className=cls;if(value!==undefined)e.textContent=value;
 if(parent)parent.appendChild(e);return e;
}
let lastCategory='';
for(const g of groups){
 if(g.category!==lastCategory){node('h2',$('sections'),'category',g.category);lastCategory=g.category;}
 const section=node('section',$('sections'));
 node('h3',section,'',g.title);node('p',section,'small',g.note);
 const wrap=node('div',section,'table-scroll'),table=node('table',wrap);
 const thead=node('thead',table),tr=node('tr',thead);
 for(const label of ['Parameter','Aktuell','Neuer Wert','Einheit / Bereich','Status'])node('th',tr,'',label);
 const tbody=node('tbody',table);
 for(const d of g.rows){
  const row=node('tr',tbody),label=node('td',row);
  label.textContent=d.name;
  const act=node('td',row),av=node('span',act,'current','–');actuals.set(d.id,av);
  const inputcell=node('td',row);
  if(!d.readOnly){
   const input=node('input',inputcell);input.type='text';input.inputMode='numeric';
   input.setAttribute('aria-label',d.name+' neuer Wert');input.disabled=true;
   input.addEventListener('input',validate);inputs.set(d.id,input);
  }else node('span',inputcell,'range','Nur Anzeige');
  const area=node('td',row,'range');
  area.textContent=d.readOnly?d.unit:(d.unit+' · '+d.min+'–'+d.max);
  const state=node('td',row,'state','–');states.set(d.id,state);
 }
}
function note(message,kind=''){
 $('notice').textContent=message;$('notice').className=kind;
}
function numberFor(id){
 const raw=inputs.get(id).value;
 if(!/^[0-9]+$/.test(raw))return null;
 const n=Number(raw);return Number.isSafeInteger(n)?n:null;
}
function canEdit(){return !!snapshot&&snapshot.owner===true&&!snapshot.busy&&!saving;}
function validate(){
 const values={},issues=new Map();let changed=0;
 for(const d of editable){
  const input=inputs.get(d.id),n=numberFor(d.id),old=baseline[d.id];
  values[d.id]=n;
  if(!Number.isInteger(old)){issues.set(d.id,'Istwert fehlt');continue;}
  if(n===null||n<d.min||n>d.max)issues.set(d.id,'Bereich: '+d.min+'–'+d.max);
  else if(n!==old)changed++;
 }
 const lsr=baseline[32];
 if(Number.isInteger(lsr)){
  for(const d of editable.filter(p=>p.area===1)){
   if(values[d.id]!==null&&values[d.id]>=lsr)issues.set(d.id,'Vor Endlage ('+lsr+')');
  }
 }
 if(values[1]!==null&&values[2]!==null&&values[1]>values[2]){
  issues.set(1,'V_MIN über V_MAX');issues.set(2,'V_MAX unter V_MIN');
 }
 if(values[3]!==null&&values[2]!==null&&values[3]>values[2]){
  issues.set(3,'V_POS über V_MAX');issues.set(2,'V_MAX unter V_POS');
 }
 for(const d of editable){
  const input=inputs.get(d.id),state=states.get(d.id);
  const invalid=issues.has(d.id),dirty=values[d.id]!==baseline[d.id];
  input.disabled=!canEdit()||!Number.isInteger(baseline[d.id]);
  input.classList.toggle('invalid',invalid);
  input.classList.toggle('changed',!invalid&&dirty);
  state.className='state'+(invalid?' invalid':dirty?' changed':'');
  state.textContent=invalid?'Ungültig: '+issues.get(d.id):dirty?'Geändert':'Unverändert';
 }
 const allowed=canEdit()&&!reloadNeeded&&changed>0&&issues.size===0;
 $('save').disabled=!allowed;
 $('reload').disabled=saving;
 return {changed,issues,values,allowed};
}
function loadValues(data){
 if(!data||typeof data.values!=='object')throw Error('Ungültige Parameterantwort');
 snapshot=data;baseline={};reloadNeeded=false;
 for(const d of all){
  const value=data.values[String(d.id)];
  baseline[d.id]=Number.isInteger(value)?value:null;
  actuals.get(d.id).textContent=baseline[d.id]===null?'–':String(value);
  states.get(d.id).textContent=d.readOnly?(value===null?'Nicht verfügbar':'Nur Anzeige'):'Unverändert';
  if(!d.readOnly)inputs.get(d.id).value=baseline[d.id]===null?'':String(value);
 }
 validate();
}
async function fetchSnapshot(){
 const r=await fetch('/api/v1/parameters?token='+encodeURIComponent(token),{cache:'no-store'});
 if(!r.ok)throw Error('HTTP '+r.status);
 return r.json();
}
async function refresh(){
 if(saving)return;
 try{
  const data=await fetchSnapshot();
  loadValues(data);
  if(data.owner)note('Aktuelle Controllerwerte geladen · REMOTE · Bearbeitung möglich.','good');
  else note('Nur Anzeige: Für Änderungen unter „Bedienung“ REMOTE übernehmen.','');
 }catch(e){snapshot=null;validate();note('FY-Parameter nicht erreichbar: '+e.message,'bad');}
}
async function request(action,fields){
 const body=new URLSearchParams(Object.assign({token},fields));
 const r=await fetch('/api/v1/parameters/'+action,{
  method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8'},
  body:body.toString(),cache:'no-store'});
 let result=null;
 try{result=await r.json();}catch(e){}
 if(!r.ok||!result||result.result!=='ACK')
  throw Error((result&&result.reason)||('HTTP '+r.status));
}
function changedOf(area,values){
 return editable.filter(d=>d.area===area&&values[d.id]!==baseline[d.id]);
}
function motorOrder(rows,values){
 const byId=new Map(rows.map(d=>[d.id,d])),order=[];
 const max=byId.get(2);
 if(max&&values[2]>baseline[2])order.push(max);
 for(const id of [1,3])if(byId.has(id))order.push(byId.get(id));
 if(max&&values[2]<baseline[2])order.push(max);
 for(const d of rows)if(![1,2,3].includes(d.id))order.push(d);
 return order;
}
async function save(){
 const check=validate();if(!check.allowed)return;
 const changes1=changedOf(1,check.values),changes2=changedOf(2,check.values),changes3=changedOf(3,check.values);
 saving=true;validate();
 let completed=0,commands=0,areaName='';
 try{
  const latest=await fetchSnapshot();
  if(!latest.owner||latest.busy)throw Error('REMOTE-Berechtigung oder Stillstand fehlt');
  for(const d of editable){
   if(check.values[d.id]!==baseline[d.id] &&
      latest.values[String(d.id)]!==baseline[d.id])
     throw Error('FY-Wert von '+d.name+' inzwischen geändert · Abbrechen');
  }
  for(const [area,rows] of [[1,changes1],[2,changes2],[3,changes3]]){
   if(!rows.length)continue;
   areaName=area===1?'Gleispositionen':area===2?'Fahren':'Referenzieren';
   const order=area===2?motorOrder(rows,check.values):rows;
   for(const d of order){
    note(areaName+': setze '+d.name+' …','');
    await request('set',{id:String(d.id),value:String(check.values[d.id])});
    commands++;
   }
   note(areaName+': sichere NVM-Bereich …','');
   await request('save',{area:String(area)});
   completed++;
  }
  const fresh=await fetchSnapshot();
  for(const d of [...changes1,...changes2,...changes3]){
   if(fresh.values[String(d.id)]!==check.values[d.id])
    throw Error('Rückleseprüfung fehlgeschlagen: '+d.name);
  }
  loadValues(fresh);
  note('Gespeichert und rückgelesen: '+commands+' Parameter in '+completed+
       ' NVM-Bereich(en).'+(changes2.length||changes3.length?' Bitte neu referenzieren.':''),'good');
 }catch(e){
  reloadNeeded=true;
  note('Speichern nicht vollständig bestätigt ('+areaName+'): '+e.message+
       '. Einzelne RAM-/NVM-Werte können bereits geändert sein. STOP bleibt wirksam. Vor einem neuen Versuch bitte Abbrechen und Istwerte neu laden.','bad');
  try{
   const current=await fetchSnapshot();snapshot=current;
   for(const d of all){
    const value=current.values[String(d.id)];
    actuals.get(d.id).textContent=Number.isInteger(value)?String(value):'–';
   }
  }catch(ignore){}
 }finally{saving=false;validate();}
}
async function heartbeat(){
 if(!token||heartbeatPending)return;
 heartbeatPending=true;
 try{
  const r=await fetch('/api/v1/heartbeat',{
   method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8'},
   body:new URLSearchParams({token}).toString(),cache:'no-store'});
  if(!r.ok){
   token='';try{sessionStorage.removeItem('fy_owner_token');}catch(ignore){}
   if(snapshot){snapshot.owner=false;validate();}
   note('REMOTE-Bedienhoheit nicht mehr gültig. Unter „Bedienung“ erneut übernehmen.','warn');
  }
 }catch(e){}finally{heartbeatPending=false;}
}
window.addEventListener('beforeunload',event=>{
 if(saving||editable.some(d=>numberFor(d.id)!==baseline[d.id]&&Number.isInteger(baseline[d.id]))){
  event.preventDefault();event.returnValue='';
 }
});
$('reload').addEventListener('click',()=>{if(!saving)refresh();});
$('save').addEventListener('click',save);
setInterval(()=>{if(token)heartbeat();},2000);
setInterval(async()=>{
 if(saving)return;
 try{
  const next=await fetchSnapshot();
  snapshot=next;validate();
  if(!next.owner&&token)note('REMOTE-Bedienhoheit verloren. Bitte unter „Bedienung“ erneut übernehmen.','warn');
 }catch(e){snapshot=null;validate();note('Verbindung zum FY verloren. Nicht speichern.','bad');}
},4000);
refresh();
</script>
</body></html>)FYPARAM";
static const char FY_INFO_PAGE[] PROGMEM = R"FYINFO(<!doctype html>
<html lang="de">
<head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>FY UVB · Info</title><style>
:root{color-scheme:dark;--panel:#152b3a;--edge:#426174;--muted:#9db1c0}
*{box-sizing:border-box}
body{margin:0;background:linear-gradient(150deg,#122b3b,#091722);color:#edf5fa;font:16px/1.5 system-ui,-apple-system,Segoe UI,sans-serif}
.fy-nav{display:flex;align-items:center;gap:5px;flex-wrap:wrap;max-width:1190px;margin:0 auto;padding:12px 20px 2px}
.fy-nav a{display:inline-block;padding:9px 15px;border:1px solid transparent;border-radius:8px;color:#b9d1df;text-decoration:none;font-size:14px;font-weight:650}
.fy-nav a:hover,.fy-nav a:focus-visible{background:#234b5f;border-color:#41697a;color:#fff}
.fy-nav a[aria-current="page"]{background:#1b5367;border-color:#3a8196;color:#edfaff}
main{max-width:1190px;margin:0 auto;padding:22px 20px 35px}
h1{font-size:clamp(23px,3vw,33px);margin:0 0 15px}
section{background:var(--panel);border:1px solid var(--edge);border-radius:10px;padding:20px;max-width:760px}
p{margin:8px 0;color:var(--muted)}
section a{color:#40d4e8}
@media(max-width:650px){.fy-nav{padding:10px 10px 2px;gap:3px}.fy-nav a{padding:8px 10px;font-size:13px}main{padding:14px 10px}}
</style></head>
<body><nav class="fy-nav" aria-label="Hauptnavigation">
<a href="/">Bedienung</a>
<a href="/diagnostics">Diagnose</a>
<a href="/parameters">Parameter</a>
<a href="/network">Netzwerk</a>
<a href="/info" aria-current="page">Info</a>
</nav>
<main><h1>FY UVB · Info</h1><section><h2>FY UVB</h2>
<p>Hier entsteht unsere Info-Seite. Inhalt und Gestaltung legen wir später gemeinsam fest.</p>
<p>Bereits vorhanden: <a href="/ota">Firmware-Update (OTA)</a></p></section></main>
</body></html>)FYINFO";
