#pragma once

/**
 * @file FyDiagPage.h
 * @brief HTTP-Diagnoseansicht mit integriertem OTA-Dialog.
 * @note OTA nutzt die bestehenden Endpunkte und die physische STOP-Freigabe.
 */
#include <Arduino.h>

static const char FY_DIAG_PAGE[] PROGMEM = R"FYDIAG(<!doctype html>
<html lang="de">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>FY UVB · Diagnose</title>
<style>
:root{color-scheme:dark;--bg:#0b1b26;--panel:#142a38;--edge:#3f6174;--ink:#edf6fb;--mute:#9bb0bf;--good:#85ec93;--warn:#ffcd8c;--bad:#ff8f96}
*{box-sizing:border-box}body{background:linear-gradient(150deg,#142d3c,#091520);color:var(--ink);font:15px/1.55 system-ui,-apple-system,Segoe UI,sans-serif;margin:0}
main{max-width:1100px;margin:auto;padding:22px 18px 50px}
header{display:flex;align-items:center;flex-wrap:wrap;gap:13px;margin-bottom:16px}
h1{font-size:clamp(24px,3vw,32px);margin:0}h2{font-size:17px;margin:0 0 9px}
a{color:#56dbf1}.small{font-size:13px;color:var(--mute)}
.grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:12px}
.card{background:var(--panel);border:1px solid var(--edge);border-radius:11px;padding:15px;margin:0 0 12px;min-width:0}
.wide{grid-column:span 3}.metric{display:flex;justify-content:space-between;align-items:baseline;gap:12px;border-bottom:1px solid #304b5b;padding:6px 0}
.metric:last-child{border-bottom:none}.metric span{color:var(--mute)}.metric strong{font-variant-numeric:tabular-nums;text-align:right;overflow-wrap:anywhere}
.good{color:var(--good)}.warn{color:var(--warn)}.bad{color:var(--bad)}
.pills{display:grid;grid-template-columns:repeat(4,1fr);gap:8px}.sensor{padding:12px 8px;border:1px solid #496379;border-radius:8px;text-align:center;background:#193241}
.sensor.on{border-color:#8fdb98;background:#17472d}.sensor strong{display:block;font-size:20px}.sensor label{display:block;color:var(--mute);font-size:12px}
.ota-layout{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1.15fr);gap:20px;align-items:start}
.ota-field{display:block;color:var(--ink);font-weight:550;margin:12px 0 7px}
#otabin{width:100%;padding:11px;background:#102633;border:1px dashed #7393a7;border-radius:8px;color:var(--ink);font:inherit}
#otago{padding:10px 19px;margin:12px 0 4px;background:#1f849a;border:1px solid #65c7d7;border-radius:8px;color:white;font:inherit;font-weight:650;cursor:pointer}
#otago:disabled{opacity:.42;cursor:default}
#otabar{display:block;width:100%;height:19px;margin:9px 0;accent-color:#45bfce}
#otamessage{white-space:pre-wrap;overflow-wrap:anywhere;min-height:22px}
#otastatus{font-weight:650;color:var(--ink);margin:7px 0}
#otaslot{overflow-wrap:anywhere}
.ota-help{margin:8px 0;line-height:1.55}
.raw-summary{font-weight:700;font-size:17px;cursor:pointer}
.raw-summary:hover{color:#87e0f0}
@media(max-width:720px){.ota-layout{grid-template-columns:1fr}}
pre{white-space:pre-wrap;overflow-wrap:anywhere;max-height:350px;overflow:auto;background:#091b27;border-radius:7px;padding:12px;font-size:12px;color:#d6edf2}
footer{margin-top:8px;color:var(--mute);font-size:13px}
@media(max-width:720px){main{padding:15px 10px}.grid{grid-template-columns:1fr 1fr}.wide{grid-column:span 2}}
@media(max-width:480px){.grid{grid-template-columns:1fr}.wide{grid-column:span 1}.pills{grid-template-columns:repeat(2,1fr)}}

/* Gemeinsame, schlanke FY-Hauptnavigation (Entwurf #195). */
.fy-nav{display:flex;align-items:center;gap:5px;flex-wrap:wrap;max-width:1190px;margin:0 auto;padding:12px 20px 2px}
.fy-nav a{display:inline-block;padding:9px 15px;border:1px solid transparent;border-radius:8px;color:#b9d1df;text-decoration:none;font-size:14px;font-weight:650}
.fy-nav a:hover,.fy-nav a:focus-visible{background:#234b5f;border-color:#41697a;color:#fff}
.fy-nav a[aria-current="page"]{background:#1b5367;border-color:#3a8196;color:#edfaff}
@media(max-width:650px){.fy-nav{padding:10px 10px 2px;gap:3px}.fy-nav a{padding:8px 10px;font-size:13px}}
</style>
</head>
<body>
<nav class="fy-nav" aria-label="Hauptnavigation">
<a href="/">Bedienung</a>
<a href="/diagnostics" aria-current="page">Diagnose</a>
<a href="/parameters">Parameter</a>
<a href="/network">Netzwerk</a>
<a href="/info">Info</a>
</nav>
<main>
<header><h1>FY UVB · Diagnose</h1><span class="small" id="connection">Verbinde …</span></header>
<div class="grid">
<section class="card"><h2>Motor und Bühne</h2>
<div class="metric"><span>Zustand</span><strong id="state">–</strong></div>
<div class="metric"><span>STOP-Verriegelung</span><strong id="latch">–</strong></div>
<div class="metric"><span>Treiber</span><strong id="driver">–</strong></div>
<div class="metric"><span>Referenz</span><strong id="ref">–</strong></div>
<div class="metric"><span>Position</span><strong id="pos">–</strong></div>
<div class="metric"><span>Gleis (bestätigt / Ziel)</span><strong id="track">–</strong></div>
<div class="metric"><span>Richtung</span><strong id="direction">–</strong></div>
</section>
<section class="card"><h2>System</h2>
<div class="metric"><span>Firmware</span><strong id="firmware">–</strong></div>
<div class="metric"><span>Uptime</span><strong id="uptime">–</strong></div>
<div class="metric"><span>Flash</span><strong id="flash">–</strong></div>
<div class="metric"><span>Freier Heap</span><strong id="heap">–</strong></div>
<div class="metric"><span>Minimum freier Heap</span><strong id="heapMin">–</strong></div>
<div class="metric"><span>NVM Fehler / Gültigkeit</span><strong id="nvm">–</strong></div>
</section>
<section class="card"><h2>Kommunikation</h2>
<div class="metric"><span>Betriebsart</span><strong id="mode">LOCAL</strong></div>
<div class="metric"><span>Websteuerung</span><strong id="control">–</strong></div>
<div class="metric"><span>WLAN / RSSI</span><strong id="wifi">–</strong></div>
<div class="metric"><span>IP</span><strong id="ip">–</strong></div>
<div class="metric"><span>HTTP RX / TX</span><strong id="counts">–</strong></div>
<div class="metric"><span>Letzter Befehl</span><strong id="last">–</strong></div>
<div class="metric"><span>Letzte Antwort</span><strong id="reply">–</strong></div>
</section>
<section class="card wide"><h2>Lichtschranken und Sensoren</h2>
<p class="small">Rohpegel (HIGH / LOW). Die Bedeutung „aktiv“ hängt von der Sensorbeschaltung ab; hier wird bewusst keine Endlage interpretiert.</p>
<div class="pills">
<div id="lsL" class="sensor"><strong>–</strong><label>LSL · G36</label></div>
<div id="lsR" class="sensor"><strong>–</strong><label>LSR · G39</label></div>
<div id="lsRef" class="sensor"><strong>–</strong><label>LSREF · G34</label></div>
<div id="lsBelt" class="sensor"><strong>–</strong><label>LS4 · G35</label></div>
</div>
</section>
<section class="card"><h2>FreeRTOS-Queues</h2>
<div class="metric"><span>Befehle</span><strong id="commands">–</strong></div>
<div class="metric"><span>STOP-Priorität</span><strong id="priority">–</strong></div>
<div class="metric"><span>UART-Ereignisse</span><strong id="uart">–</strong></div>
<div class="metric"><span>Keyboard-Ereignisse</span><strong id="keyboard">–</strong></div>
<div class="metric"><span>HTTP-Ereignisse</span><strong id="http">–</strong></div>
</section>
<section class="card wide" aria-labelledby="otaTitle">
<h2 id="otaTitle">Firmware-Update (OTA)</h2>
<div class="ota-layout">
<div>
<h3 style="font-size:15px;margin:8px 0 5px">Bereitschaft und Sicherheit</h3>
<p id="otastatus" role="status">Prüfe OTA-Bereitschaft …</p>
<p id="otaslot" class="small"></p>
<p class="small ota-help">Die Bühne muss stehen, der Treiber AUS und STOP verriegelt sein.
Anschließend die <strong>rote STOP-Taste am FY mindestens 3 Sekunden</strong> gedrückt halten.
Die physische OTA-Freigabe gilt 120 Sekunden.</p>
<p class="small ota-help">Während des Updates bleibt der Motor gesperrt. STOP bleibt lokal wirksam.
Nach erfolgreicher Übertragung und Prüfung startet der FY automatisch neu.
Die gespeicherten Netzwerk-, Gleis- und Motorparameter bleiben erhalten.</p>
</div>
<div>
<h3 style="font-size:15px;margin:8px 0 5px">Neue Firmware laden</h3>
<form id="otauploadForm">
<label class="ota-field" for="otabin">PlatformIO-Firmware auswählen: <code>.pio/build/esp32dev/firmware.bin</code></label>
<input type="file" id="otabin" accept=".bin,application/octet-stream" required>
<button id="otago" type="submit" disabled>Firmware aktualisieren</button>
</form>
<label for="otabar" id="otaprogressLabel" class="small">Noch kein Upload</label>
<progress id="otabar" value="0" max="100">0 %</progress>
<p id="otamessage" role="status" aria-live="polite"></p>
<p class="small">Nur im vertrauenswürdigen Heimnetz verwenden. Für den Upload ist die physische Freigabe am FY zwingend erforderlich.</p>
</div>
</div>
</section>
<details class="card wide">
<summary class="raw-summary">Rohdaten (JSON) anzeigen</summary>
<pre id="raw" aria-live="off">Warte auf /api/v1/diagnostics …</pre>
</details>
</div>
<footer>Diagnosewerte 1× pro Sekunde · OTA nur nach physischer STOP-Freigabe · kein UART-Trace durch die Diagnoseabfragen</footer>
</main>
<script>
'use strict';
const $=id=>document.getElementById(id);
function show(id,v){$(id).textContent=v===null||v===undefined?'–':String(v);}
function bytes(n){return Number.isFinite(n)?Math.round(n/1024)+' KiB':'–';}
function sensor(id,value){
  const e=$(id); e.querySelector('strong').textContent=value===1?'HIGH':'LOW';
  e.className='sensor'+(value===1?' on':'');
}
let polling=false,lastOk=0;
async function refresh(){
  if(polling)return;
  polling=true;
  try{
    const response=await fetch('/api/v1/diagnostics',{cache:'no-store'});
    if(!response.ok)throw Error('HTTP '+response.status);
    const d=await response.json(),m=d.motor,s=d.system,n=d.network,h=d.http,q=d.queues;
    show('state',m.state);
    show('latch',m.stop_latched?'VERRIEGELT':'FREI');
    show('driver',m.driver_enabled?'EIN':'AUS');
    show('ref',m.referenced?'GÜLTIG':'UNGÜLTIG');
    show('pos',m.position_steps===null?'unbekannt':m.position_steps+' Steps');
    show('track',(m.confirmed_track||'–')+' / '+(m.target_track||'–'));
    show('direction',['Stillstand','LINKS','RECHTS'][m.direction]||'unbekannt');
    show('firmware',s.firmware);
    show('uptime',Math.floor(s.uptime_ms/1000)+' s');
    show('flash',bytes(s.flash_bytes));
    show('heap',bytes(s.heap_free_bytes));
    show('heapMin',bytes(s.heap_min_free_bytes));
    show('nvm','0x'+s.nvm_faults.toString(16).toUpperCase()+' / 0x'+s.nvm_valid.toString(16).toUpperCase());
    show('mode',m.mode);
    show('control',h.commands_enabled?'TEST AKTIV':'GESPERRT');
    show('wifi',n.connected?'verbunden · '+n.rssi+' dBm':'getrennt');
    show('ip',n.ip);
    show('counts',h.rx_count+' / '+h.tx_count);
    show('last',h.last_command);
    show('reply',h.last_result+' · '+h.last_reason);
    sensor('lsL',m.sensor_levels.LSL);sensor('lsR',m.sensor_levels.LSR);
    sensor('lsRef',m.sensor_levels.REF);sensor('lsBelt',m.sensor_levels.BELT);
    show('commands',q.commands);show('priority',q.priority);
    show('uart',q.uart_events);show('keyboard',q.keyboard_events);show('http',q.http_events);
    $('raw').textContent=JSON.stringify(d,null,2);
    lastOk=performance.now();
    $('connection').textContent='ESP32 live · '+new Date().toLocaleTimeString();
    $('connection').className='small good';
  }catch(err){
    $('connection').textContent='Verbindung gestört · '+err.message;
    $('connection').className='small bad';
  }finally{polling=false}
}
setInterval(refresh,1000);refresh();
// OTA-Dialog: unveraenderte HTTP-Endpunkte und physische Freigabe wie auf /ota.
(function(){

const el=id=>document.getElementById('ota'+(id==='otaForm'?'uploadForm':id));
let token='', ready=false, busy=false, slotBytes=0;
async function status(){
 try{
  const r=await fetch('/api/v1/ota/status',{cache:'no-store'});
  if(!r.ok)throw Error('HTTP '+r.status);
  const x=await r.json();
  token=x.csrf||'';
  slotBytes=x.slot_bytes||0;
  ready=!!x.armed&&!!x.supported&&!x.active&&!x.prepared;
  el('status').textContent=x.active?'Firmware-Update läuft – Motor gesperrt':
    x.armed?'OTA freigegeben – noch '+Math.ceil(x.arm_ms/1000)+' Sekunden':
    x.supported?'OTA gesperrt – rote STOP-Taste 3 Sekunden halten':
                'OTA mit dieser Partitionstabelle nicht verfügbar';
  el('slot').textContent='Aktuelle Firmware '+x.firmware+
    ' · App-Slot '+x.running_slot+
    ' · OTA-Slot '+(slotBytes?Math.floor(slotBytes/1024)+' KiB':'nicht vorhanden');
  const f=el('bin').files[0];
  el('go').disabled=busy||!ready||!f||f.size>slotBytes;
  if(f&&f.size>slotBytes)el('message').textContent='Firmware zu groß für die OTA-Partition.';
  if(!busy&&x.result==='failed')el('message').textContent='Letzter OTA-Versuch fehlgeschlagen. Bisherige Firmware bleibt aktiv.';
 }catch(e){
  if(!busy)el('status').textContent='OTA-Status nicht erreichbar';
  el('go').disabled=true;
 }
}
el('bin').addEventListener('change',status);
el('otaForm').addEventListener('submit',async e=>{
 e.preventDefault();
 const f=el('bin').files[0];
 if(!f||!ready||!token||f.size<=0||f.size>slotBytes||busy)return;
 if(!f.name.toLowerCase().endsWith('.bin')){el('message').textContent='Bitte eine .bin-Datei auswählen.';return;}
 if(!confirm('Firmware '+f.name+' ('+Math.ceil(f.size/1024)+' KiB) jetzt installieren?\nDer FY startet danach automatisch neu.'))return;
 busy=true;el('go').disabled=true;
 el('message').textContent='Prüfe OTA-Freigabe …';
 try{
  const prep=await fetch('/api/v1/ota/prepare',{
   method:'POST',
   body:new URLSearchParams({csrf:token,size:String(f.size)})
  });
  if(!prep.ok)throw Error(await prep.text());
  el('message').textContent='Übertrage Firmware …';
  const data=new FormData();
  data.append('firmware',f,f.name);
  const xhr=new XMLHttpRequest();
  xhr.open('POST','/api/v1/ota/upload?csrf='+encodeURIComponent(token));
  xhr.upload.onprogress=e=>{
   if(!e.lengthComputable)return;
   const pct=Math.min(99,Math.floor(e.loaded*100/e.total));
   el('bar').value=pct;
   el('progressLabel').textContent='Übertragung: '+pct+' %';
   if(pct>=99)el('message').textContent='Übertragung abgeschlossen. Prüfe Firmware …';
  };
  xhr.onload=()=>{
   if(xhr.status===200){
    el('bar').value=100;
    el('progressLabel').textContent='100 % – Firmware geprüft';
    el('message').textContent='Update erfolgreich! Der FY startet jetzt neu. Danach die Seite neu laden.';
   }else{
    el('message').textContent='Update fehlgeschlagen: '+xhr.responseText;
   }
   busy=false;
  };
  xhr.onerror=()=>{el('message').textContent='Verbindung abgebrochen. Bei unvollständigem Upload bleibt die bisherige Firmware aktiv.';busy=false;};
  xhr.send(data);
 }catch(err){el('message').textContent='OTA konnte nicht gestartet werden: '+err.message;busy=false;}
});
status();setInterval(()=>{if(!busy)status();},1500);

})();
</script>
</body></html>)FYDIAG";
