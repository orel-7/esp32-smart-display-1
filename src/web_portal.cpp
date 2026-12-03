#include "web_portal.h"
#include "board_config.h"
#include "app_state.h"
#include "media_player.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <time.h>

static AsyncWebServer server(80);
static File uploadFile;
static bool uploadRejected = false;

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>SmartPin Studio</title>
<style>
:root{--bg:#000;--card:#1c1c1e;--txt:#fff;--mut:#8e8e93;--acc:#0a84ff;--rad:18px}
*{box-sizing:border-box;font-family:-apple-system,BlinkMacSystemFont,"SF Pro Display",sans-serif}
body{margin:0;background:var(--bg);color:var(--txt);padding:16px;max-width:680px;margin:auto}
h1{font-size:26px;font-weight:700;margin:8px 0 18px;letter-spacing:-0.5px}
.card{background:var(--card);border-radius:var(--rad);padding:18px;margin-bottom:16px}
h2{font-size:17px;margin:0 0 12px;font-weight:600}
input,select,button{width:100%;padding:11px 14px;border-radius:12px;border:none;margin:6px 0;font-size:15px}
input,select{background:#2c2c2e;color:#fff}
button{background:var(--acc);color:#fff;font-weight:600;cursor:pointer}
button.sec{background:#2c2c2e}
button.del{background:#ff453a}
.row{display:flex;gap:8px;align-items:center}
.circle-wrap{width:240px;height:240px;border-radius:50%;overflow:hidden;border:3px solid var(--acc);margin:12px auto;background:#111;position:relative}
canvas{width:240px;height:240px;display:block}
.item{display:flex;justify-content:space-between;align-items:center;padding:8px 0;border-bottom:1px solid #2c2c2e}
.msg{padding:10px;border-radius:10px;margin:8px 0;display:none}
.err{background:#ff453a33;color:#ff6961}.ok{background:#30d15833;color:#30d158}
</style>
</head>
<body>
<h1>SmartPin Studio</h1>
<div id="msg" class="msg"></div>

<div class="card">
  <h2>Media &amp; Circular Crop (240x240)</h2>
  <input type="file" id="fileIn" accept=".jpg,.jpeg,.png,.gif">
  <div class="circle-wrap"><canvas id="prev" width="240" height="240"></canvas></div>
  <div class="row">
    <input type="range" id="zoom" min="0.5" max="2.5" step="0.05" value="1">
    <input type="number" id="dur" value="5" min="1" max="60" style="width:90px" title="Seconds">
  </div>
  <button onclick="uploadMedia()">Upload to SmartPin</button>
  <div id="mediaList"></div>
</div>

<div class="card">
  <h2>Theme &amp; Display</h2>
  <select id="themeSel">
    <option value="0">Robot (Cyan)</option>
    <option value="1">Spaceship (Amber)</option>
    <option value="2">Pixel Cat (Coral)</option>
    <option value="3">Retro Game (Phosphor)</option>
  </select>
  <button onclick="saveTheme()">Apply Theme</button>
</div>

<div class="card">
  <h2>Business Card</h2>
  <select id="bizIdx" onchange="loadBiz()">
    <option value="0">Profile 1 (Personal)</option>
    <option value="1">Profile 2 (Event)</option>
    <option value="2">Profile 3 (Funny)</option>
  </select>
  <input id="bName" placeholder="Name / Nickname">
  <input id="bTag" placeholder="Short tagline">
  <input id="bUrl" placeholder="https://... (QR Link)">
  <button onclick="saveBiz()">Save Business Card</button>
</div>

<div class="card">
  <h2>Home Wi-Fi Setup</h2>
  <div class="row">
    <select id="ssidList"><option value="">Scan networks...</option></select>
    <button class="sec" style="width:110px" onclick="scanWifi()">Scan</button>
  </div>
  <input id="wPass" type="password" placeholder="Wi-Fi Password">
  <button onclick="connectWifi()">Connect &amp; Save</button>
</div>

<script>
let imgObj=null, cfg={};
const cv=document.getElementById('prev'), ctx=cv.getContext('2d');
function showMsg(t,ok){const m=document.getElementById('msg');m.textContent=t;m.className='msg '+(ok?'ok':'err');m.style.display='block';setTimeout(()=>m.style.display='none',4000);}

document.getElementById('fileIn').onchange=e=>{
  const f=e.target.files[0]; if(!f)return;
  if(f.size>2*1024*1024){showMsg('File too large (max 2MB)',false);return;}
  if(f.name.toLowerCase().endsWith('.gif')){imgObj=null;ctx.fillStyle='#222';ctx.fillRect(0,0,240,240);ctx.fillStyle='#fff';ctx.fillText('GIF Ready: '+f.name,20,120);return;}
  const r=new FileReader();
  r.onload=ev=>{imgObj=new Image();imgObj.onload=drawPrev;imgObj.src=ev.target.result;};
  r.readAsDataURL(f);
};
document.getElementById('zoom').oninput=drawPrev;
function drawPrev(){
  if(!imgObj)return;
  const z=parseFloat(document.getElementById('zoom').value);
  ctx.fillStyle='#000';ctx.fillRect(0,0,240,240);
  const s=Math.max(240/imgObj.width,240/imgObj.height)*z;
  const w=imgObj.width*s,h=imgObj.height*s;
  ctx.drawImage(imgObj,(240-w)/2,(240-h)/2,w,h);
}

async function uploadMedia(){
  const f=document.getElementById('fileIn').files[0];
  if(!f){showMsg('Select a file first',false);return;}
  const dur=document.getElementById('dur').value||5;
  const fd=new FormData();
  if(f.name.toLowerCase().endsWith('.gif')){
    fd.append('file',f,f.name);
  }else{
    const blob=await new Promise(res=>cv.toBlob(res,'image/jpeg',0.88));
    fd.append('file',blob,f.name.replace(/\.[^.]+$/,'')+'.jpg');
  }
  const r=await fetch('/api/upload?dur='+dur,{method:'POST',body:fd});
  const j=await r.json();
  showMsg(j.msg|| (j.ok?'Uploaded!':'Failed'),j.ok);
  loadState();
}

async function loadState(){
  const r=await fetch('/api/state'); cfg=await r.json();
  document.getElementById('themeSel').value=cfg.theme;
  loadBiz();
  const ml=document.getElementById('mediaList'); ml.innerHTML='';
  (cfg.media||[]).forEach((m,i)=>{
    ml.innerHTML+=`<div class="item"><span>${m.file} (${m.dur}s)</span><button class="del" style="width:70px;padding:6px" onclick="delMedia(${i})">Del</button></div>`;
  });
}
async function delMedia(i){await fetch('/api/media/delete?idx='+i,{method:'POST'});loadState();}
async function saveTheme(){
  await fetch('/api/theme?id='+document.getElementById('themeSel').value,{method:'POST'});
  showMsg('Theme updated',true);
}
function loadBiz(){
  const i=document.getElementById('bizIdx').value;
  if(!cfg.biz||!cfg.biz[i])return;
  document.getElementById('bName').value=cfg.biz[i].name;
  document.getElementById('bTag').value=cfg.biz[i].tagline;
  document.getElementById('bUrl').value=cfg.biz[i].url;
}
async function saveBiz(){
  const i=document.getElementById('bizIdx').value;
  const body=JSON.stringify({idx:parseInt(i),name:bName.value,tagline:bTag.value,url:bUrl.value});
  await fetch('/api/biz',{method:'POST',headers:{'Content-Type':'application/json'},body});
  showMsg('Business Card saved',true);loadState();
}
async function scanWifi(){
  const r=await fetch('/api/wifi/scan'); const list=await r.json();
  const s=document.getElementById('ssidList'); s.innerHTML='';
  list.forEach(n=>{s.innerHTML+=`<option value="${n}">${n}</option>`;});
}
async function connectWifi(){
  const ssid=document.getElementById('ssidList').value, pass=document.getElementById('wPass').value;
  if(!ssid){showMsg('Select a network',false);return;}
  await fetch('/api/wifi/connect',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({ssid,pass})});
  showMsg('Connecting... check device screen',true);
}
loadState();
</script>
</body>
</html>
)rawliteral";

void initWiFiAndWeb() {
    WiFi.mode(WIFI_AP_STA);
    if (appConfig.wifiSsid.length() > 0) {
        WiFi.begin(appConfig.wifiSsid.c_str(), appConfig.wifiPass.c_str());
        uint32_t start = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start < 7000) {
            delay(200);
        }
    }

    if (WiFi.status() != WL_CONNECTED) {
        WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS);
    } else {
        configTime(2 * 3600, 3600, "pool.ntp.org", "time.nist.gov");
    }

    MDNS.begin("smartpin");

    server.on("/", HTTP_GET, [](AsyncWebServerRequest* req) {
        req->send(200, "text/html", INDEX_HTML);
    });

    server.on("/api/state", HTTP_GET, [](AsyncWebServerRequest* req) {
        JsonDocument doc;
        doc["theme"] = (int)appConfig.theme;
        JsonArray b = doc["biz"].to<JsonArray>();
        for (int i = 0; i < 3; i++) {
            JsonObject o = b.add<JsonObject>();
            o["name"] = bizProfiles[i].name;
            o["tagline"] = bizProfiles[i].tagline;
            o["url"] = bizProfiles[i].url;
        }
        JsonArray m = doc["media"].to<JsonArray>();
        for (auto& item : mediaPlaylist) {
            JsonObject o = m.add<JsonObject>();
            o["file"] = item.filename;
            o["dur"] = item.durationSec;
        }
        String out;
        serializeJson(doc, out);
        req->send(200, "application/json", out);
    });

    server.on("/api/theme", HTTP_POST, [](AsyncWebServerRequest* req) {
        if (req->hasParam("id")) {
            appConfig.theme = (ThemeID)constrain(req->getParam("id")->value().toInt(), 0, THEME_COUNT - 1);
            saveConfig();
        }
        req->send(200, "application/json", "{\"ok\":true}");
    });

    server.on("/api/media/delete", HTTP_POST, [](AsyncWebServerRequest* req) {
        if (req->hasParam("idx")) {
            int idx = req->getParam("idx")->value().toInt();
            if (idx >= 0 && idx < (int)mediaPlaylist.size()) {
                LittleFS.remove(mediaPlaylist[idx].filename);
                mediaPlaylist.erase(mediaPlaylist.begin() + idx);
                saveMediaPlaylist();
            }
        }
        req->send(200, "application/json", "{\"ok\":true}");
    });

    server.on("/api/upload", HTTP_POST,
        [](AsyncWebServerRequest* req) {
            if (uploadRejected) {
                req->send(413, "application/json", "{\"ok\":false,\"msg\":\"File too large or unsupported\"}");
            } else {
                req->send(200, "application/json", "{\"ok\":true,\"msg\":\"Uploaded\"}");
            }
        },
        [](AsyncWebServerRequest* req, String filename, size_t index, uint8_t* data, size_t len, bool final) {
            if (index == 0) {
                uploadRejected = false;
                String lower = filename;
                lower.toLowerCase();
                if (!lower.endsWith(".jpg") && !lower.endsWith(".jpeg") && !lower.endsWith(".png") && !lower.endsWith(".gif")) {
                    uploadRejected = true;
                    return;
                }
                String path = "/media/" + filename;
                uploadFile = LittleFS.open(path, "w");
            }
            if (!uploadRejected && uploadFile) {
                if (index + len > MAX_UPLOAD_FILE_BYTES) {
                    uploadRejected = true;
                    uploadFile.close();
                    LittleFS.remove("/media/" + filename);
                    return;
                }
                uploadFile.write(data, len);
            }
            if (final && !uploadRejected && uploadFile) {
                uploadFile.close();
                uint16_t dur = req->hasParam("dur") ? req->getParam("dur")->value().toInt() : 5;
                mediaPlaylist.push_back({ "/media/" + filename, dur, false });
                saveMediaPlaylist();
            }
        }
    );

    server.on("/api/biz", HTTP_POST, [](AsyncWebServerRequest* req){}, nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total) {
            JsonDocument doc;
            if (!deserializeJson(doc, data, len)) {
                int idx = constrain((int)(doc["idx"] | 0), 0, 2);
                bizProfiles[idx].name    = doc["name"] | bizProfiles[idx].name;
                bizProfiles[idx].tagline = doc["tagline"] | bizProfiles[idx].tagline;
                bizProfiles[idx].url     = doc["url"] | bizProfiles[idx].url;
                saveConfig();
            }
            req->send(200, "application/json", "{\"ok\":true}");
        }
    );

    server.on("/api/wifi/scan", HTTP_GET, [](AsyncWebServerRequest* req) {
        int n = WiFi.scanNetworks();
        JsonDocument doc;
        JsonArray arr = doc.to<JsonArray>();
        for (int i = 0; i < n; i++) arr.add(WiFi.SSID(i));
        String out;
        serializeJson(doc, out);
        req->send(200, "application/json", out);
    });

    server.on("/api/wifi/connect", HTTP_POST, [](AsyncWebServerRequest* req){}, nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total) {
            JsonDocument doc;
            if (!deserializeJson(doc, data, len)) {
                appConfig.wifiSsid = doc["ssid"] | "";
                appConfig.wifiPass = doc["pass"] | "";
                saveConfig();
                WiFi.begin(appConfig.wifiSsid.c_str(), appConfig.wifiPass.c_str());
            }
            req->send(200, "application/json", "{\"ok\":true}");
        }
    );

    server.begin();
}

void handleWiFiLoop() {
    // Keep AP alive if STA disconnects
}
