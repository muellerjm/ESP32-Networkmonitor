#ifndef WEBSERVER_H
#define WEBSERVER_H

#if !defined(HTTP_GET)
typedef enum {
  HTTP_GET     = 0b00000001,
  HTTP_POST    = 0b00000010,
  HTTP_DELETE  = 0b00000100,
  HTTP_PUT     = 0b00001000,
  HTTP_PATCH   = 0b00010000,
  HTTP_HEAD    = 0b00100000,
  HTTP_OPTIONS = 0b01000000,
  HTTP_ANY     = 0b01111111,
} WebRequestMethod;
#endif

#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include "config.h"
#include "storage.h"

AsyncWebServer server(80);

// Single-Page-App - eine kleine Seite, alles AJAX
const char PAGE_SPA[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32-Networkmonitor</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:'Segoe UI',sans-serif;background:#1e1e1e;color:#ccc}
.w{max-width:920px;margin:0 auto;padding:16px}
h1{color:#e0e0e0;font-size:1.5em;font-weight:400;margin-bottom:16px}
h1 span{color:#4fc3f7;font-size:.7em;margin-left:8px}
h2{color:#aaa;font-size:1em;font-weight:400;margin:18px 0 10px;padding-bottom:6px;border-bottom:1px solid #2a2a2a}
nav{display:flex;gap:6px;margin-bottom:18px}
nav a{color:#888;text-decoration:none;padding:7px 16px;border-radius:5px;background:#252525;border:1px solid #333;cursor:pointer}
nav a:hover,nav a.a{background:#333;color:#fff;border-color:#555}
table{width:100%;border-collapse:separate;border-spacing:0;background:#252525;border-radius:6px;overflow:hidden}
th{padding:10px 12px;text-align:left;background:#2a2a2a;color:#777;font-weight:500;font-size:.8em;text-transform:uppercase;letter-spacing:.5px}
td{padding:8px 12px;border-top:1px solid #2a2a2a;font-size:.9em}
tr:hover td{background:#2a2a2a}
.ok{color:#66bb6a}.w2{color:#ffa726}.fl{color:#ef5350}.un{color:#555}
.b{display:inline-block;padding:2px 8px;border-radius:10px;font-size:.8em;font-weight:500}
.b.ok{background:#1b3a1b}.b.w2{background:#3a2e1b}.b.fl{background:#3a1b1b}.b.un{background:#2a2a2a}
.d{display:inline-block;width:7px;height:7px;border-radius:50%;margin-right:5px}
.d.ok{background:#66bb6a}.d.w2{background:#ffa726}.d.fl{background:#ef5350}.d.un{background:#555}
input,select{background:#2a2a2a;color:#ccc;border:1px solid #444;padding:8px 10px;border-radius:5px;font-size:.9em;width:100%}
input:focus,select:focus{outline:none;border-color:#4fc3f7}
input[type=checkbox]{width:auto}
.fg{display:grid;grid-template-columns:110px 1fr;gap:8px 12px;max-width:420px;align-items:center}
.fg label{color:#777;font-size:.85em}
button{background:#333;color:#ccc;border:1px solid #444;padding:7px 14px;border-radius:5px;cursor:pointer;font-size:.85em}
button:hover{background:#444;color:#fff}
.bg{background:#2e7d32;color:#fff;border-color:#2e7d32}
.bg:hover{background:#388e3c}
.br{background:#c62828;color:#fff;border-color:#c62828}
.br:hover{background:#e53935}
.msg{padding:10px;margin-bottom:12px;border-radius:5px;background:#252525;display:none;font-size:.9em}
.p{display:none}
.p.v{display:block}
@media(max-width:600px){.fg{grid-template-columns:1fr}}
</style></head><body><div class="w">
<h1>ESP32-Networkmonitor <span id="cnt"></span> <span id="mqs" style="font-size:.7em"></span></h1>
<nav><a onclick="show(0)" id="t0" class="a">Status</a><a onclick="show(1)" id="t1">Geraete</a><a onclick="show(2)" id="t2">Konfiguration</a></nav>
<div id="msg" class="msg"></div>
<div id="p0" class="p v">
<table><thead><tr><th>Name</th><th>IP</th><th>Typ</th><th>Fails</th><th>Status</th></tr></thead>
<tbody id="st"></tbody></table></div>
<div id="p1" class="p">
<table><thead><tr><th>Name</th><th>IP</th><th>Typ</th><th>Aktionen</th></tr></thead>
<tbody id="dt"></tbody></table>
<h2>Geraet hinzufuegen / bearbeiten</h2>
<input type="hidden" id="eid" value="">
<div class="fg">
<label>Name</label><input type="text" id="dn" maxlength="31" placeholder="z.B. Router">
<label>IP</label><input type="text" id="di" maxlength="15" placeholder="192.168.1.1">
<label>Typ</label><select id="dy" onchange="tc()"><option value="0">Ping</option><option value="1">TCP</option><option value="2">MPING</option></select>
<span id="pr" style="display:contents"><label>Port</label><input type="number" id="dp" value="80" min="1" max="65535"></span>
<span id="tr" style="display:none"><label>Topic</label><input type="text" id="dq" maxlength="47" placeholder="z.B. test/device1"></span>
</div>
<div style="margin-top:12px;display:flex;gap:6px">
<button id="ba" class="bg" onclick="sd()">Hinzufuegen</button>
<button id="bc" class="br" onclick="cf()" style="display:none">Abbrechen</button>
</div>
<h2>Import / Export</h2>
<div style="display:flex;gap:8px;align-items:center">
<button onclick="ex()">Export</button>
<button onclick="$('fi').click()">Import</button>
<input type="file" id="fi" accept=".json" style="display:none" onchange="im(this)">
</div></div>
<div id="p2" class="p">
<h2>WiFi</h2>
<div class="fg">
<label>SSID</label><input type="text" id="cs" maxlength="32">
<label>Passwort</label><input type="password" id="cp" maxlength="64">
</div>
<h2>Netzwerk</h2>
<div class="fg">
<label>DHCP</label><input type="checkbox" id="cd" onchange="td()">
</div>
<div id="sf" class="fg" style="margin-top:8px">
<label>IP</label><input type="text" id="ci" maxlength="15">
<label>Gateway</label><input type="text" id="cg" maxlength="15">
<label>Subnetz</label><input type="text" id="cn" maxlength="15">
<label>DNS</label><input type="text" id="cx" maxlength="15">
</div>
<h2>Monitor</h2>
<div class="fg">
<label>Intervall (s)</label><input type="number" id="cv" min="2" max="3600">
<label>UTC Offset</label><input type="number" id="cu" min="-12" max="14">
<label>Checks bis FAIL</label><input type="number" id="ft" min="1" max="20" title="Anzahl Fehlversuche bis FAIL (darunter WARNING)">
</div>
<h2>MQTT</h2>
<div class="fg">
<label>Broker</label><input type="text" id="mb" maxlength="63" placeholder="192.168.1.100">
<label>Port</label><input type="number" id="mp" value="1883" min="1" max="65535">
<label>User</label><input type="text" id="mu" maxlength="32" placeholder="(optional)">
<label>Passwort</label><input type="password" id="mw" maxlength="32" placeholder="(optional)">
</div>
<h2>MPING</h2>
<div class="fg">
<label>Intervall (s)</label><input type="number" id="mi" value="5" min="1" max="60">
<label>Fenster (s)</label><input type="number" id="mf" value="25" min="5" max="300">
<label>Min Antworten</label><input type="number" id="mr" value="4" min="1" max="50">
</div>
<h2>Display</h2>
<div class="fg">
<label>Timeout (Sek)</label><input type="number" id="dto" min="0" max="9999" placeholder="0 = deaktiviert">
</div>
<h2>Speaker</h2>
<div class="fg">
<label>Aktiv</label><input type="checkbox" id="se">
<label>FAIL Melodie</label><div style="display:flex;gap:6px"><input type="text" id="sf2" maxlength="127" placeholder="RTTTL z.B. Alarm:d=4,o=5,b=160:a,p,a"><button type="button" onclick="st('sf2')" style="white-space:nowrap">Test</button></div>
<label>OK Melodie</label><div style="display:flex;gap:6px"><input type="text" id="so" maxlength="127" placeholder="RTTTL (nach Recovery)"><button type="button" onclick="st('so')" style="white-space:nowrap">Test</button></div>
</div>
<div style="margin-top:14px;display:flex;gap:8px">
<button class="bg" onclick="sc()">Speichern</button>
<button class="br" onclick="if(confirm('Neustart?'))fetch('/api/restart',{method:'POST'})">Neustart</button>
</div></div>
</div>
<script>
let tab=0;
function show(t){tab=t;for(let i=0;i<3;i++){document.getElementById('p'+i).className='p'+(i==t?' v':'');document.getElementById('t'+i).className=i==t?'a':''}if(t==1)ld();if(t==2)lc();}
function $(i){return document.getElementById(i)}
function msg(t,ok){let m=$('msg');m.textContent=t;m.style.display='block';m.style.borderLeft='3px solid '+(ok?'#66bb6a':'#ef5350');m.style.color=ok?'#66bb6a':'#ef5350';setTimeout(()=>{m.style.display='none'},3000)}
function rs(){
fetch('/api/status').then(r=>r.json()).then(d=>{
let h='';d.forEach(e=>{
let c=e.s==1?'ok':e.s==2?'w2':e.s==3?'fl':'un';
let s=e.s==1?'OK':e.s==2?'WARN':e.s==3?'FAIL':'---';
let y=e.t==2?'MPING':e.t==1?e.p:'PING';
let fc=e.tf>0?'<span class="fl">'+e.tf+'</span>':'<span class="un">0</span>';
let addr=e.t==2?(e.q||'-'):e.i;
let bg=e.ck?' style="background:#0d1b4a"':'';
h+='<tr'+bg+'><td><span class="d '+c+'"></span>'+e.n+'</td><td>'+addr+'</td><td>'+y+'</td><td>'+fc+'</td><td><span class="b '+c+'">'+s+'</span></td></tr>';
});
$('st').innerHTML=h||'<tr><td colspan="5" style="text-align:center;color:#555;padding:24px">Keine Geraete</td></tr>';
let ok=d.filter(e=>e.s==1).length;
$('cnt').textContent=ok+'/'+d.length+' OK';
})}
function ld(){
fetch('/api/devices').then(r=>r.json()).then(d=>{
let h='';d.forEach((e,i)=>{
let y=e.type==2?'MPING':e.type==1?e.port:'PING';
let addr=e.type==2?(e.topic||'-'):e.ip;
let pb=e.paused?'Resume':'Pause';let pc=e.paused?' style=\"background:#1565c0;color:#fff;border-color:#1565c0;width:70px\"':' style=\"width:70px\"';
h+="<tr><td>"+e.name+"</td><td>"+addr+"</td><td>"+y+"</td><td><button onclick=\"dp("+i+")\""+pc+">"+pb+"</button> <button onclick=\"ed("+i+",'"+e.name+"','"+e.ip+"',"+e.type+","+e.port+",'"+(e.topic||'')+"')\">Bearbeiten</button> <button class='br' onclick=\"dd("+i+")\">Loeschen</button></td></tr>";
});
$('dt').innerHTML=h||'<tr><td colspan="4" style="text-align:center;color:#555;padding:24px">Keine Geraete</td></tr>';
})}
function sd(){
let id=$('eid').value;let n=$('dn').value.trim();let ip=$('di').value.trim();
let t=+$('dy').value;let p=+$('dp').value||80;let q=$('dq').value.trim();
if(!n){msg('Name noetig',0);return}
if(t==2&&!q){msg('Topic noetig fuer MPING',0);return}
if(t!=2&&!ip){msg('IP noetig',0);return}
let b={name:n,ip:ip,type:t,port:p,topic:q};
if(id!==''){fetch('/api/devices?id='+id,{method:'PUT',headers:{'Content-Type':'application/json'},body:JSON.stringify(b)}).then(r=>r.json()).then(d=>{msg(d.ok?'Gespeichert':'Fehler',d.ok);ld();cf()})
}else{fetch('/api/devices',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b)}).then(r=>r.json()).then(d=>{msg(d.ok?'Hinzugefuegt':'Fehler: '+(d.error||''),d.ok);ld();cf()})}}
function ed(id,n,ip,t,p,q){$('dn').value=n;$('di').value=ip;$('dy').value=t;$('dp').value=p;$('dq').value=q||'';$('eid').value=id;$('ba').textContent='Speichern';$('bc').style.display='inline-block';tc();$('dn').focus()}
function dd(id){if(!confirm('Loeschen?'))return;fetch('/api/devices?id='+id,{method:'DELETE'}).then(r=>r.json()).then(d=>{msg(d.ok?'Geloescht':'Fehler',d.ok);ld()})}
function cf(){$('dn').value='';$('di').value='';$('dy').value='0';$('dp').value='80';$('dq').value='';$('eid').value='';$('ba').textContent='Hinzufuegen';$('bc').style.display='none';tc()}
function tc(){let v=$('dy').value;$('pr').style.display=v=='1'?'contents':'none';$('tr').style.display=v=='2'?'contents':'none'}
function lc(){
fetch('/api/config').then(r=>r.json()).then(c=>{
$('cs').value=c.ssid||'';$('cp').value=c.pass||'';$('cd').checked=c.dhcp!==false;
$('ci').value=c.ip||'';$('cg').value=c.gw||'';$('cn').value=c.sn||'255.255.255.0';$('cx').value=c.dns||'';
$('cv').value=c.interval||60;$('cu').value=c.utcOffset!=null?c.utcOffset:1;$('ft').value=c.failThreshold||3;
$('mb').value=c.mqttBroker||'';$('mp').value=c.mqttPort||1883;$('mu').value=c.mqttUser||'';$('mw').value=c.mqttPass||'';
$('mi').value=c.mpingInterval||5;$('mf').value=c.mpingWindow||25;$('mr').value=c.mpingMinReplies||4;
$('dto').value=c.displayTimeout||0;$('se').checked=c.speakerEnabled!==false;$('sf2').value=c.failMelody||'';$('so').value=c.okMelody||'';td()})}
function sc(){
let c={ssid:$('cs').value,pass:$('cp').value,dhcp:$('cd').checked,ip:$('ci').value,gw:$('cg').value,sn:$('cn').value,dns:$('cx').value,interval:+$('cv').value||60,utcOffset:+$('cu').value||0,failThreshold:+$('ft').value||3,
mqttBroker:$('mb').value,mqttPort:+$('mp').value||1883,mqttUser:$('mu').value,mqttPass:$('mw').value,
mpingInterval:+$('mi').value||5,mpingWindow:+$('mf').value||25,mpingMinReplies:+$('mr').value||4,
displayTimeout:+$('dto').value||0,speakerEnabled:$('se').checked,failMelody:$('sf2').value,okMelody:$('so').value};
fetch('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(c)}).then(r=>r.json()).then(d=>{msg(d.ok?'Gespeichert! Neustart fuer WiFi-Aenderungen.':'Fehler',d.ok)})}
function td(){let d=$('cd').checked;['ci','cg','cn','cx'].forEach(f=>{$(f).disabled=d;$(f).style.opacity=d?.4:1})}
function ex(){fetch('/api/devices').then(r=>r.json()).then(d=>{let b=new Blob([JSON.stringify(d,null,2)],{type:'application/json'});let a=document.createElement('a');a.href=URL.createObjectURL(b);a.download='devices.json';a.click()})}
function im(el){if(!el.files[0])return;let r=new FileReader();r.onload=function(){try{let d=JSON.parse(r.result);if(!Array.isArray(d)){msg('Ungueltige Datei',0);return}if(!confirm('Alle Geraete ersetzen mit '+d.length+' aus Datei?'))return;fetch('/api/devices/import',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(d)}).then(r=>r.json()).then(x=>{msg(x.ok?x.count+' Geraete importiert':'Fehler',x.ok);ld()})}catch(e){msg('JSON Fehler: '+e.message,0)}};r.readAsText(el.files[0]);el.value=''}
function st(id){let m=$(id).value.trim();if(!m){msg('Melodie eingeben',false);return}fetch('/api/speaker/test',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({melody:m})}).then(r=>r.json()).then(d=>{msg(d.ok?'Spielt...':'Fehler',d.ok)})}
function dp(id){fetch('/api/devices/pause?id='+id,{method:'POST'}).then(r=>r.json()).then(d=>{if(d.ok){msg(d.paused?'Pausiert':'Fortgesetzt',true);ld()}else{msg('Fehler',false)}})}
rs();setInterval(rs,1000);
function mq(){fetch('/api/mqtt').then(r=>r.json()).then(d=>{let e=$('mqs');if(!d.configured){e.textContent=''}else{e.textContent=d.connected?'MQTT OK':'MQTT !';e.style.color=d.connected?'#66bb6a':'#ef5350'}})}
mq();setInterval(mq,3000);
</script></body></html>
)rawliteral";

// --- API Handlers ---

void handleGetDevices(AsyncWebServerRequest* request) {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  for (int i = 0; i < MAX_DEVICES; i++) {
    if (!devices[i].active) continue;
    JsonObject obj = arr.add<JsonObject>();
    obj["name"] = devices[i].name;
    obj["ip"] = devices[i].ip;
    obj["type"] = (int)devices[i].checkType;
    obj["port"] = devices[i].tcpPort;
    obj["paused"] = devices[i].paused;
    if (devices[i].checkType == CHECK_MPING) {
      obj["topic"] = devices[i].mqttTopic;
    }
  }
  String json;
  serializeJson(doc, json);
  request->send(200, "application/json", json);
}

void handleGetStatus(AsyncWebServerRequest* request) {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  for (int i = 0; i < MAX_DEVICES; i++) {
    if (!devices[i].active) continue;
    JsonObject obj = arr.add<JsonObject>();
    obj["n"] = devices[i].name;
    obj["i"] = devices[i].ip;
    obj["t"] = (int)devices[i].checkType;
    obj["p"] = devices[i].tcpPort;
    obj["s"] = (int)devices[i].status;
    obj["tf"] = devices[i].totalFails;
    if (i == checkingDeviceIndex || (checkingDeviceIndex < 0 && i == lastCheckedDeviceIndex)) obj["ck"] = true;
    if (devices[i].checkType == CHECK_MPING) {
      obj["q"] = devices[i].mqttTopic;
    }
  }
  String json;
  serializeJson(doc, json);
  request->send(200, "application/json", json);
}

void handleGetConfig(AsyncWebServerRequest* request) {
  JsonDocument doc;
  doc["ssid"] = config.wifiSSID;
  doc["pass"] = config.wifiPass;
  doc["dhcp"] = config.useDHCP;
  doc["ip"] = config.staticIP;
  doc["gw"] = config.gateway;
  doc["sn"] = config.subnet;
  doc["dns"] = config.dns;
  doc["interval"] = config.checkInterval;
  doc["utcOffset"] = config.utcOffset;
  doc["failThreshold"] = config.failThreshold;
  doc["mqttBroker"] = config.mqttBroker;
  doc["mqttPort"] = config.mqttPort;
  doc["mqttUser"] = config.mqttUser;
  doc["mqttPass"] = config.mqttPass;
  doc["mpingInterval"] = config.mpingInterval;
  doc["mpingWindow"] = config.mpingWindow;
  doc["mpingMinReplies"] = config.mpingMinReplies;
  doc["displayTimeout"] = config.displayTimeout;
  doc["speakerEnabled"] = config.speakerEnabled;
  doc["failMelody"] = config.failMelody;
  doc["okMelody"] = config.okMelody;
  String json;
  serializeJson(doc, json);
  request->send(200, "application/json", json);
}

void handleGetMqttStatus(AsyncWebServerRequest* request) {
  JsonDocument doc;
  doc["configured"] = strlen(config.mqttBroker) > 0;
  doc["connected"] = mqttClient.connected();
  String json;
  serializeJson(doc, json);
  request->send(200, "application/json", json);
}

// --- Webserver starten ---

void setupWebServer() {
  // SPA - eine einzige Seite
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
    request->send_P(200, "text/html", PAGE_SPA);
  });

  // API
  server.on("/api/devices", HTTP_GET, handleGetDevices);
  server.on("/api/status", HTTP_GET, handleGetStatus);
  server.on("/api/config", HTTP_GET, handleGetConfig);
  server.on("/api/mqtt", HTTP_GET, handleGetMqttStatus);

  // Speaker Test
  server.addHandler(new AsyncCallbackJsonWebHandler("/api/speaker/test", [](AsyncWebServerRequest* request, JsonVariant& json) {
    JsonObject obj = json.as<JsonObject>();
    const char* melody = obj["melody"] | "";
    if (strlen(melody) == 0) {
      request->send(400, "application/json", "{\"ok\":false}");
      return;
    }
    speakerPlayMelody(melody);
    request->send(200, "application/json", "{\"ok\":true}");
  }));

  server.on("/api/devices/pause", HTTP_POST, [](AsyncWebServerRequest* request) {
    if (!request->hasParam("id")) { request->send(400, "application/json", "{\"ok\":false}"); return; }
    int id = request->getParam("id")->value().toInt();
    int activeIdx = 0, realIdx = -1;
    for (int i = 0; i < MAX_DEVICES; i++) {
      if (!devices[i].active) continue;
      if (activeIdx == id) { realIdx = i; break; }
      activeIdx++;
    }
    if (realIdx < 0) { request->send(404, "application/json", "{\"ok\":false}"); return; }
    devices[realIdx].paused = !devices[realIdx].paused;
    saveDevices();
    displayNeedsUpdate = true;
    String json = "{\"ok\":true,\"paused\":" + String(devices[realIdx].paused ? "true" : "false") + "}";
    request->send(200, "application/json", json);
  });

  // Devices POST + PUT
  AsyncCallbackJsonWebHandler* devHandler = new AsyncCallbackJsonWebHandler("/api/devices", [](AsyncWebServerRequest* request, JsonVariant& json) {
    JsonObject obj = json.as<JsonObject>();

    if (request->method() == HTTP_PUT) {
      if (!request->hasParam("id")) {
        request->send(400, "application/json", "{\"ok\":false,\"error\":\"id fehlt\"}");
        return;
      }
      int id = request->getParam("id")->value().toInt();
      int activeIdx = 0, realIdx = -1;
      for (int i = 0; i < MAX_DEVICES; i++) {
        if (!devices[i].active) continue;
        if (activeIdx == id) { realIdx = i; break; }
        activeIdx++;
      }
      if (realIdx < 0) { request->send(404, "application/json", "{\"ok\":false}"); return; }

      strlcpy(devices[realIdx].name, obj["name"] | devices[realIdx].name, sizeof(devices[realIdx].name));
      strlcpy(devices[realIdx].ip, obj["ip"] | devices[realIdx].ip, sizeof(devices[realIdx].ip));
      int devType = obj["type"] | 0;
      devices[realIdx].checkType = devType == 2 ? CHECK_MPING : (devType == 1 ? CHECK_TCP : CHECK_PING);
      devices[realIdx].tcpPort = obj["port"] | 80;
      strlcpy(devices[realIdx].mqttTopic, obj["topic"] | "", sizeof(devices[realIdx].mqttTopic));
      devices[realIdx].mpingReplyCount = 0;
      devices[realIdx].mpingWindowStart = 0;
      devices[realIdx].status = STATUS_UNKNOWN;
      devices[realIdx].failCount = 0;
      saveDevices();
      displayNeedsUpdate = true;
      request->send(200, "application/json", "{\"ok\":true}");
    } else {
      const char* name = obj["name"] | "";
      const char* ip = obj["ip"] | "";
      if (strlen(name) == 0 || strlen(ip) == 0) {
        request->send(400, "application/json", "{\"ok\":false,\"error\":\"Name und IP noetig\"}");
        return;
      }
      int slot = -1;
      for (int i = 0; i < MAX_DEVICES; i++) {
        if (!devices[i].active) { slot = i; break; }
      }
      if (slot < 0) { request->send(400, "application/json", "{\"ok\":false,\"error\":\"Max erreicht\"}"); return; }

      strlcpy(devices[slot].name, name, sizeof(devices[slot].name));
      strlcpy(devices[slot].ip, ip, sizeof(devices[slot].ip));
      int devType = obj["type"] | 0;
      devices[slot].checkType = devType == 2 ? CHECK_MPING : (devType == 1 ? CHECK_TCP : CHECK_PING);
      devices[slot].tcpPort = obj["port"] | 80;
      strlcpy(devices[slot].mqttTopic, obj["topic"] | "", sizeof(devices[slot].mqttTopic));
      devices[slot].mpingReplyCount = 0;
      devices[slot].mpingWindowStart = 0;
      devices[slot].status = STATUS_UNKNOWN;
      devices[slot].failCount = 0;
      devices[slot].totalFails = 0;
      devices[slot].lastOkTime = 0;
      devices[slot].active = true;
      countActiveDevices();
      saveDevices();
      displayNeedsUpdate = true;
      request->send(200, "application/json", "{\"ok\":true}");
    }
  });
  devHandler->setMethod(HTTP_POST | HTTP_PUT);
  server.addHandler(devHandler);

  // Devices DELETE
  server.on("/api/devices", HTTP_DELETE, [](AsyncWebServerRequest* request) {
    if (!request->hasParam("id")) { request->send(400, "application/json", "{\"ok\":false}"); return; }
    int id = request->getParam("id")->value().toInt();
    int activeIdx = 0, realIdx = -1;
    for (int i = 0; i < MAX_DEVICES; i++) {
      if (!devices[i].active) continue;
      if (activeIdx == id) { realIdx = i; break; }
      activeIdx++;
    }
    if (realIdx < 0) { request->send(404, "application/json", "{\"ok\":false}"); return; }

    devices[realIdx].active = false;
    memset(&devices[realIdx], 0, sizeof(Device));
    countActiveDevices();
    saveDevices();
    displayNeedsUpdate = true;
    request->send(200, "application/json", "{\"ok\":true}");
  });

  // Config POST
  server.addHandler(new AsyncCallbackJsonWebHandler("/api/config", [](AsyncWebServerRequest* request, JsonVariant& json) {
    JsonObject obj = json.as<JsonObject>();
    strlcpy(config.wifiSSID, obj["ssid"] | config.wifiSSID, sizeof(config.wifiSSID));
    strlcpy(config.wifiPass, obj["pass"] | config.wifiPass, sizeof(config.wifiPass));
    config.useDHCP = obj["dhcp"] | true;
    strlcpy(config.staticIP, obj["ip"] | "", sizeof(config.staticIP));
    strlcpy(config.gateway, obj["gw"] | "", sizeof(config.gateway));
    strlcpy(config.subnet, obj["sn"] | "255.255.255.0", sizeof(config.subnet));
    strlcpy(config.dns, obj["dns"] | "", sizeof(config.dns));
    config.checkInterval = obj["interval"] | 60;
    config.utcOffset = obj["utcOffset"] | 1;
    config.failThreshold = obj["failThreshold"] | 3;
    strlcpy(config.mqttBroker, obj["mqttBroker"] | "", sizeof(config.mqttBroker));
    config.mqttPort = obj["mqttPort"] | 1883;
    strlcpy(config.mqttUser, obj["mqttUser"] | "", sizeof(config.mqttUser));
    strlcpy(config.mqttPass, obj["mqttPass"] | "", sizeof(config.mqttPass));
    config.mpingInterval = obj["mpingInterval"] | 5;
    config.mpingWindow = obj["mpingWindow"] | 25;
    config.mpingMinReplies = obj["mpingMinReplies"] | 4;
    config.displayTimeout = obj["displayTimeout"] | 0;
    config.speakerEnabled = obj["speakerEnabled"] | true;
    strlcpy(config.failMelody, obj["failMelody"] | "", sizeof(config.failMelody));
    strlcpy(config.okMelody, obj["okMelody"] | "", sizeof(config.okMelody));
    saveConfig();
    configTime(config.utcOffset * 3600, 0, "pool.ntp.org", "time.nist.gov");
    request->send(200, "application/json", "{\"ok\":true}");
  }));

  // Devices Import (ersetzt alle)
  server.addHandler(new AsyncCallbackJsonWebHandler("/api/devices/import", [](AsyncWebServerRequest* request, JsonVariant& json) {
    JsonArray arr = json.as<JsonArray>();
    // Alle Geraete loeschen
    memset(devices, 0, sizeof(devices));
    int count = 0;
    for (JsonObject obj : arr) {
      if (count >= MAX_DEVICES) break;
      strlcpy(devices[count].name, obj["name"] | "", sizeof(devices[count].name));
      strlcpy(devices[count].ip, obj["ip"] | "", sizeof(devices[count].ip));
      int t = obj["type"] | 0;
      devices[count].checkType = t == 2 ? CHECK_MPING : (t == 1 ? CHECK_TCP : CHECK_PING);
      devices[count].tcpPort = obj["port"] | 80;
      strlcpy(devices[count].mqttTopic, obj["topic"] | "", sizeof(devices[count].mqttTopic));
      devices[count].status = STATUS_UNKNOWN;
      devices[count].active = true;
      count++;
    }
    countActiveDevices();
    saveDevices();
    displayNeedsUpdate = true;
    String resp = "{\"ok\":true,\"count\":" + String(count) + "}";
    request->send(200, "application/json", resp);
  }));

  // Restart
  server.on("/api/restart", HTTP_POST, [](AsyncWebServerRequest* request) {
    request->send(200, "application/json", "{\"ok\":true}");
    delay(500);
    ESP.restart();
  });

  server.begin();
  Serial.println("Webserver gestartet");
}

#endif
