#ifndef WEBUI_H
#define WEBUI_H

// Weboberflaeche des Leckagesensors (eine Seite, Daten ueber /api/status
// und /api/config, OTA-Upload aus /rc_common.js).
static const char WEBUI_HTML[] = R"HTML(<!doctype html>
<html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Leckagesensor</title>
<style>
:root{--bg:#f3f5f6;--p:#fff;--ink:#18232b;--mut:#5b6a74;--line:#d5dde2;--acc:#0a7f8c;--bad:#c62828;--ok:#2e7d32;--water:#9fd8e0}
@media (prefers-color-scheme:dark){:root{--bg:#11181c;--p:#192227;--ink:#e3eaee;--mut:#93a3ad;--line:#2c3a42;--acc:#3cc2cf;--bad:#f28b82;--ok:#81c784;--water:#1f5f69}}
body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.45 system-ui,sans-serif}
header{background:var(--acc);color:#fff;padding:10px 16px;display:flex;justify-content:space-between;flex-wrap:wrap;gap:6px}
header b{font-size:17px}
nav{display:flex;flex-wrap:wrap;gap:4px;padding:8px 16px;border-bottom:1px solid var(--line);background:var(--p)}
nav button{border:0;background:none;padding:6px 10px;color:var(--mut);font:inherit;cursor:pointer;border-bottom:2px solid transparent}
nav button.on{color:var(--ink);border-bottom-color:var(--acc);font-weight:600}
main{max-width:720px;margin:0 auto;padding:16px}
.card{background:var(--p);border:1px solid var(--line);border-radius:8px;padding:12px 14px;margin-bottom:12px}
h2{font-size:15px;margin:0 0 8px}
.big{font-size:26px;font-weight:700;margin:2px 0 6px}
.big.ok{color:var(--ok)}.big.bad{color:var(--bad)}
.kv{display:grid;grid-template-columns:auto 1fr;gap:4px 14px}.kv span:nth-child(odd){color:var(--mut)}
.bar{height:22px;border-radius:6px;background:var(--bg);border:1px solid var(--line);position:relative;overflow:hidden;margin:4px 0 10px}
.bar i{position:absolute;inset:0 auto 0 0;background:var(--water)}
.bar b{position:absolute;top:-2px;bottom:-2px;width:2px;background:var(--bad)}
.bar span{position:relative;padding-left:8px;font-size:13px;line-height:22px}
label{display:flex;justify-content:space-between;align-items:center;gap:10px;padding:5px 0;flex-wrap:wrap}
select,input{font:inherit;color:var(--ink);background:var(--p);border:1px solid var(--line);border-radius:5px;padding:4px 6px}
button.b{font:inherit;border:1px solid var(--acc);background:var(--acc);color:#fff;border-radius:5px;padding:6px 12px;cursor:pointer}
button.d{font:inherit;border:1px solid var(--bad);background:var(--bad);color:#fff;border-radius:5px;padding:6px 12px;cursor:pointer}
button.s{font:inherit;border:1px solid var(--line);background:var(--p);color:var(--ink);border-radius:5px;padding:6px 12px;cursor:pointer}
.row{display:flex;flex-wrap:wrap;gap:8px;align-items:center;margin-top:8px}
.mut{color:var(--mut);font-size:13px}.bad{color:var(--bad)}.ok{color:var(--ok)}
[hidden]{display:none!important}
</style></head><body>
<header><b>Leckagesensor</b><span id="hdr"></span></header>
<nav id="nav"><button data-t="over" class="on">Übersicht</button><button data-t="set">Einstellungen</button><button data-t="sys">WLAN &amp; System</button></nav>
<main>
<section id="t-over">
 <div class="card"><h2>Zustand</h2><div class="big" id="state">…</div>
  <div id="s1"></div><div id="s2"></div>
  <div class="row"><button class="s" id="test">Alarm 10 s testen</button><span id="tmsg" class="mut"></span></div></div>
 <div class="card"><h2>Status</h2><div class="kv" id="st"></div></div>
</section>
<section id="t-set" hidden>
 <div class="card"><h2>Messung und Alarm</h2>
  <label>Fühlertyp <select id="ftyp"><option value="0">Eigenbau (100 kΩ)</option><option value="1">Grove Water Sensor (1 MΩ)</option><option value="2">Modul mit Transistor (S8050)</option><option value="3">Ohne VCC (interner Pull-up)</option></select></label>
  <label>Schwelle (Nässe) <select id="thr"></select></label>
  <label>Alarm nach <select id="asec"></select></label>
  <label>Fühler 2 benutzen <select id="s2u"><option value="0">Aus</option><option value="1">An</option></select></label>
  <label>Alarmausgang <select id="aout"><option value="0">Aus</option><option value="1">Dauer</option><option value="2">Blinken</option></select></label>
  <p class="mut">Nässe 0 % = trocken, 100 % = Kurzschluss zwischen den Fühlern. Bei sauberem Süßwasser die Schwelle senken. Ein anderer Fühlertyp setzt die Schwelle auf dessen Vorschlag (Eigenbau 30 %, Grove 50 %, Modul 30 %) und misst beim Grove länger (250 ms statt 50 ms). Grove und Modul: VCC bzw. + an den Takt-GPIO, nie an 5 V. „Ohne VCC“: nur Signal und GND, der ESP misst mit seinem internen Pull-up und meldet nass/trocken (0 oder 100 %), die Spannung steht als Info dabei; Schwelle ohne Bedeutung. Der Alarm geht wieder aus, wenn es genauso lange trocken ist.</p>
  <h2>CRSF</h2>
  <label>Moduladresse <select id="madr"></select></label>
  <label>Telemetrie ID <select id="tid"></select></label>
  <label id="rgbrow">LED Farbfolge <select id="rgb"><option value="1">RGB (S3-Zero)</option><option value="0">GRB</option></select></label>
  <p class="mut">Telemetrie: Temperatur-Frame mit drei Werten. Wert 1 = Alarm (0 oder 100), Wert 2 und 3 = Nässe Fühler 1 und 2 in %. In EdgeTX „Sensoren suchen“, dann den Alarm-Sensor z.&nbsp;B. „Leck“ nennen.</p>
  <div class="row"><button class="b" id="saveSet">Speichern</button><span id="smsg" class="mut"></span></div>
 </div>
</section>
<section id="t-sys" hidden>
 <div class="card"><h2>WLAN</h2>
  <label>Name (SSID) <input id="ssid" maxlength="32"></label>
  <label>Passwort (min. 8) <input id="pass" maxlength="64" type="password" placeholder="unverändert"></label>
  <label>IP-Adresse <input id="ip" maxlength="15"></label>
  <label>Gerätename <input id="dnam" maxlength="23"></label>
  <label>Auto-WLAN ohne RC-Signal <select id="wauto"><option value="0">Aus</option><option value="1">Ein</option></select></label>
  <label>Auto-WLAN nach (s) <input id="wtmo" type="number" min="5" max="240"></label>
  <label>WLAN dauerhaft an <select id="walw"><option value="0">Aus</option><option value="1">Ein</option></select></label>
  <p class="mut">BOOT-Taste 2 s halten schaltet das WLAN ein oder aus.</p>
  <div class="row"><button class="b" id="saveSys">Speichern</button><button class="s" id="rst">Neustart</button><span id="ymsg" class="mut"></span></div>
 </div>
 <div class="card"><h2>Einstellungen sichern</h2>
  <div class="row"><button class="s" id="exp">Export als Datei</button><label class="s" style="padding:6px 12px;border:1px solid var(--line);border-radius:5px">Import <input type="file" id="imp" accept=".json" hidden></label></div>
  <p id="bmsg" class="mut"></p></div>
 <div class="card"><h2>Werkseinstellung</h2><div id="rc-factory"></div></div>
 <div class="card"><h2>Firmware-Update</h2>
  <div class="row"><input type="file" id="ota" accept=".bin"></div><p id="omsg" class="mut"></p></div>
</section>
</main>
<script src="/rc_common.js"></script>
<script>
rcFactoryCard(document.getElementById('rc-factory'),{btn:'d',btn2:'s',
  items:['Fühlertyp, Schwelle, Alarmzeit, Fühler 2, Alarmausgang','Modul-Adresse, Telemetrie-ID','WLAN-Name, Passwort, Gerätename','LED-Farbfolge'],
  keep:'nichts im Modul, vorher ggf. „Export als Datei“',pass:'12345678'});
var $=function(i){return document.getElementById(i);};
function post(u,d){return fetch(u,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(d||{})}).then(function(r){return r.json();}).catch(function(){return {ok:false,error:'offline'};});}
function msg(id,r,t){$(id).textContent=r&&r.ok?t:'Fehler: '+(window.rcErrText?rcErrText(r?r.error:''):(r?r.error:''));}
function opts(el,a,b,step,unit){var o='';for(var v=a;v<=b;v+=step)o+='<option value="'+v+'">'+v+unit+'</option>';$(el).innerHTML=o;}
opts('thr',5,95,5,' %');opts('asec',1,30,1,' s');opts('tid',0,31,1,'');
(function(){var o='';for(var i=0;i<16;i++)o+='<option value="'+i+'">'+i+' (0x'+(0xC0+i).toString(16).toUpperCase()+')</option>';$('madr').innerHTML=o;})();
document.querySelectorAll('#nav button').forEach(function(b){b.onclick=function(){
  document.querySelectorAll('#nav button').forEach(function(x){x.classList.toggle('on',x===b);});
  ['over','set','sys'].forEach(function(t){$('t-'+t).hidden=t!==b.dataset.t;});};});
function kv(el,rows){$(el).innerHTML=rows.map(function(r){return '<span>'+r[0]+'</span><span>'+r[1]+'</span>';}).join('');}
function bar(el,name,w,mv,thr,on){if(!on){$(el).innerHTML='<div class="mut">'+name+': nicht benutzt</div>';return;}
  $(el).innerHTML='<div>'+name+': <b class="'+(w>=thr?'bad':'ok')+'">'+(w>=thr?'nass':'trocken')+'</b> <span class="mut">('+mv+' mV)</span></div>'+
  '<div class="bar"><i style="width:'+w+'%"></i><b style="left:'+thr+'%"></b><span>'+w+' %</span></div>';}
function loadCfg(){fetch('/api/config').then(function(r){return r.json();}).then(function(c){
  window.LT=c.sensorType;$('ftyp').value=c.sensorType;$('thr').value=c.thr;$('asec').value=c.alarmSec;$('s2u').value=c.s2?1:0;$('aout').value=c.outMode;
  $('madr').value=c.moduleAddr;$('tid').value=c.teleId;$('rgb').value=c.ledRgb?1:0;$('rgbrow').hidden=!c.rgbLed;
  $('ssid').value=c.ssid;$('ip').value=c.ip;$('dnam').value=c.devName;$('wauto').value=c.wifiAuto?1:0;$('wtmo').value=c.wifiTimeout;$('walw').value=c.wifiAlways?1:0;});}
$('saveSet').onclick=function(){var t=+$('ftyp').value,d={sensorType:t};if(t===+(window.LT||0))d.thr=+$('thr').value;post('/api/config',Object.assign(d,{alarmSec:+$('asec').value,s2:$('s2u').value==='1',outMode:+$('aout').value,
  moduleAddr:+$('madr').value,teleId:+$('tid').value,ledRgb:$('rgb').value==='1'})).then(function(r){msg('smsg',r,'Gespeichert, gilt sofort.');loadCfg();});};
$('saveSys').onclick=function(){var d={ssid:$('ssid').value,ip:$('ip').value,devName:$('dnam').value,wifiAuto:$('wauto').value==='1',wifiTimeout:+$('wtmo').value,wifiAlways:$('walw').value==='1'};
  if($('pass').value)d.pass=$('pass').value;post('/api/config',d).then(function(r){msg('ymsg',r,'Gespeichert. WLAN-Name, Passwort und IP gelten nach dem Neustart.');});};
$('rst').onclick=function(){post('/api/restart').then(function(){$('ymsg').textContent='Startet neu …';});};
$('test').onclick=function(){post('/api/test',{on:true}).then(function(r){msg('tmsg',r,'Test-Alarm für 10 s: LED, Alarmausgang und Telemetrie.');});};
$('exp').onclick=function(){fetch('/api/config').then(function(r){return r.json();}).then(function(d){var a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob([JSON.stringify(d,null,1)],{type:'application/json'}));a.download='leckagesensor.json';a.click();});};
$('imp').onchange=function(){var f=this.files[0];if(!f)return;var rd=new FileReader();rd.onload=function(){var d=null;try{d=JSON.parse(rd.result);}catch(e){}
  if(!d||d.type!=='leckagesensor'){$('bmsg').textContent='Keine Leckagesensor-Einstellungen.';return;}
  delete d.ssid;delete d.ip;post('/api/config',d).then(function(r){msg('bmsg',r,'Geladen (WLAN-Daten bleiben unverändert).');loadCfg();});};rd.readAsText(f);this.value='';};
$('ota').onchange=function(){if(window.rcOtaUpload)rcOtaUpload(this.files[0],$('omsg'),this);};
function poll(){fetch('/api/status').then(function(r){return r.json();}).then(function(s){
  $('hdr').textContent='v'+s.version+' · '+s.board;
  var a=s.alarm||s.test;$('state').className='big '+(a?'bad':'ok');
  $('state').textContent=s.test?'Test-Alarm':s.alarm?'Wasser im Rumpf!':'Trocken';
  bar('s1','Fühler 1',s.wet[0],s.mv[0],s.thr,true);bar('s2','Fühler 2',s.wet[1],s.mv[1],s.thr,s.s2);
  kv('st',[['RC-Signal (CRSF)',s.rc?'<b class="ok">OK</b>, LQ '+s.lq+' %':'<b class="bad">kein Signal</b>'],
    ['Nasse Messungen in Folge',s.wetCount],['Alarme seit dem Start',s.alarmCount],['Status-LED',s.ledText],
    ['Moduladresse',s.moduleAddr+(s.dupAddr?' <b class="bad">(doppelt vergeben)</b>':'')],['Laufzeit',Math.floor(s.uptime/60)+' min']]);
}).catch(function(){$('hdr').textContent='nicht erreichbar';});}
loadCfg();poll();setInterval(poll,1000);
</script></body></html>)HTML";

#endif
