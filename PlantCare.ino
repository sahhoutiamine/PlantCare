#include <WiFi.h>
#include <WebServer.h>

// Optional: enter your 2.4 GHz Wi-Fi credentials here.
// Leave blank to connect directly to the ESP32's PlantCare Wi-Fi.
const char* WIFI_SSID = "";
const char* WIFI_PASSWORD = "";
const char* AP_SSID = "PlantCare-ESP32";
const char* AP_PASSWORD = "plantcare123";

const int SENSOR_PIN = 4;
const int DRY_VALUE = 2791; // provisional reference, not calibrated to this sensor
const int WET_VALUE = 988;
const unsigned long INTERVAL = 2000;
WebServer server(80);
int rawValue = 0;
float moisture = 0;
unsigned long lastSample = 0;
unsigned long sampleId = 0;

const char PAGE[] PROGMEM = R"PLANTHTML(
<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>PlantCare | Live monitoring</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#f3f6f1;color:#213a2c;font:15px/1.5 system-ui,-apple-system,sans-serif}main{max-width:1050px;margin:auto;padding:28px 22px 40px}header{display:flex;align-items:center;justify-content:space-between;gap:16px;margin-bottom:34px}.brand{display:flex;align-items:center;gap:11px;font-size:23px;font-weight:800;letter-spacing:-1px}.logo{background:#216244;color:white;width:42px;height:42px;border-radius:13px;display:grid;place-items:center}.pill{display:flex;align-items:center;gap:7px;border:1px solid #dce6db;border-radius:30px;padding:7px 12px;background:white;font-size:12px;font-weight:650}.dot{width:8px;height:8px;border-radius:50%;background:#b67e24}.online .dot{background:#249353}.offline .dot{background:#bd4944}h1{font-size:clamp(27px,4vw,39px);line-height:1.15;letter-spacing:-1.5px;margin:0 0 7px}p{margin:0}.muted{color:#64756a;font-size:13px}.eyebrow{font-size:11px;letter-spacing:1.5px;text-transform:uppercase;font-weight:750;color:#588067;margin-bottom:10px}.intro{margin-bottom:23px}.grid{display:grid;grid-template-columns:1.1fr .9fr;gap:16px}.card{background:white;border:1px solid #e0e8dd;border-radius:20px;padding:23px;min-width:0}.card h2{font-size:15px;margin:0;font-weight:700}.reading{display:flex;align-items:center;gap:20px;flex-wrap:wrap;justify-content:center;margin:19px 0 14px}.gauge{width:177px;height:177px;position:relative;display:grid;place-items:center}.gauge svg{position:absolute;inset:0;transform:rotate(-90deg)}.gauge circle{fill:none;stroke-width:12}.gauge .track{stroke:#e8eee7}.gauge .progress{stroke:#28815a;stroke-linecap:round;transition:stroke-dashoffset .4s,stroke .4s}.number{text-align:center}.number strong{display:block;font-size:40px;line-height:1.1;letter-spacing:-2px}.number small{color:#64756a;font-size:12px}.legend{display:flex;justify-content:space-between;gap:8px;font-size:11px;color:#64756a}.bar{display:flex;height:7px;gap:3px;margin:10px 0 5px;overflow:hidden;border-radius:10px}.bar i:nth-child(1){background:#e3a95a;flex:30}.bar i:nth-child(2){background:#65ab79;flex:30}.bar i:nth-child(3){background:#77a9c9;flex:40}.action{background:#eaf2e8;border-color:#dbe8d9;display:flex;flex-direction:column;justify-content:space-between;min-height:300px}.action.dry{background:#fff4e3;border-color:#eedbbd}.action.wet{background:#e9f3fa;border-color:#d5e5ef}.action.unknown{background:#f1f3ef;border-color:#e0e8dd}.icon{width:48px;height:48px;border-radius:15px;background:#ffffffb0;display:grid;place-items:center;color:#216244}.action.dry .icon{color:#a56519}.action.wet .icon{color:#397fa4}.action h3{font-size:29px;letter-spacing:-1px;line-height:1.15;margin:12px 0 8px}.action p{color:#54655a}.action footer{font-size:12px;color:#65756b;margin-top:22px;border-top:1px solid #213a2c20;padding-top:13px}.stats{display:grid;grid-template-columns:repeat(3,1fr);gap:16px;margin-top:16px}.stat strong{display:block;font-size:25px;letter-spacing:-.8px;margin:8px 0 2px;overflow-wrap:anywhere}.chart{margin-top:16px}.charthead{display:flex;justify-content:space-between;align-items:center;gap:10px;flex-wrap:wrap}.chart svg{width:100%;height:auto;display:block;margin-top:15px}.axis{fill:#718276;font-size:11px}.gridline{stroke:#e4eae3;stroke-dasharray:4 5}.note{margin-top:18px;padding:13px 15px;border:1px solid #dfe7db;border-radius:12px;font-size:12px;color:#65756b}.bottom{display:flex;justify-content:space-between;gap:10px;flex-wrap:wrap;margin-top:19px;color:#718276;font-size:12px}@media(max-width:650px){main{padding:19px 14px 30px}header{margin-bottom:24px}.grid{grid-template-columns:1fr}.stats{grid-template-columns:1fr 1fr;gap:10px}.stats .card:last-child{grid-column:1/-1}.card{padding:18px}.action{min-height:240px}.brand{font-size:20px}}
</style></head><body><main>
<header><div class="brand"><span class="logo"><svg width="25" height="25" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M20 4c-10 0-15 4-15 10a5 5 0 0 0 5 5c6 0 10-5 10-15Z"/><path d="M4 20 15 9"/></svg></span>PlantCare</div><span class="pill" id="connection" role="status"><span class="dot"></span><span id="connectionText">Connecting</span></span></header>
<section class="intro"><div class="eyebrow">Smart plant monitoring</div><h1>Your plant at a glance.</h1><p class="muted">Live soil readings and a simple watering recommendation.</p></section>
<div class="grid"><section class="card"><h2>Soil moisture</h2><p class="muted">Relative moisture index</p><div class="reading"><div class="gauge"><svg viewBox="0 0 180 180" aria-hidden="true"><circle class="track" cx="90" cy="90" r="76"/><circle id="ring" class="progress" cx="90" cy="90" r="76" stroke-dasharray="477.52" stroke-dashoffset="477.52"/></svg><div class="number"><strong id="moisture">--%</strong><small id="condition">Waiting for sensor</small></div></div></div><div class="bar"><i></i><i></i><i></i></div><div class="legend"><span>Dry &lt;30%</span><span>Moderate 30-59%</span><span>Wet 60%+</span></div></section>
<section id="action" class="card action unknown" aria-live="polite"><div><div class="eyebrow">Watering recommendation</div><span class="icon"><svg width="27" height="27" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><path d="M12 3c-2 4-7 8-7 12a7 7 0 0 0 14 0c0-4-5-8-7-12Z"/><path d="M8 15a4 4 0 0 0 4 4"/></svg></span><h3 id="recommendation">Waiting for data</h3><p id="description">Connecting to the ESP32 sensor.</p></div><footer>Prototype threshold: 30% &middot; Advisory only</footer></section></div>
<div class="stats"><section class="card stat"><h2>Raw sensor value</h2><strong id="raw">--</strong><p class="muted">12-bit ADC / GPIO 4</p></section><section class="card stat"><h2>Last reading</h2><strong id="updated">--</strong><p class="muted">Refresh every 2 seconds</p></section><section class="card stat"><h2>Device</h2><strong>ESP32-S3</strong><p class="muted">Capacitive sensor V2.0</p></section></div>
<section class="card chart"><div class="charthead"><div><h2>Moisture history</h2><p class="muted">Last 60 readings &middot; this browser session</p></div><span class="muted" id="count">0 readings</span></div><svg viewBox="0 0 600 200" role="img" aria-label="Relative moisture history"><defs><linearGradient id="fill" x1="0" y1="0" x2="0" y2="1"><stop stop-color="#4a9c6c" stop-opacity=".27"/><stop offset="1" stop-color="#4a9c6c" stop-opacity=".02"/></linearGradient></defs><g class="axis"><text x="2" y="19">100%</text><text x="10" y="59">75%</text><text x="10" y="99">50%</text><text x="10" y="139">25%</text><text x="17" y="179">0%</text><text x="40" y="197">Earlier</text><text x="588" y="197" text-anchor="end">Latest</text></g><g class="gridline"><path d="M40 15H588 M40 55H588 M40 95H588 M40 135H588 M40 175H588"/></g><path d="M40 127H588" stroke="#c78d45" stroke-dasharray="5 5" fill="none"/><path id="area" fill="url(#fill)"/><polyline id="line" fill="none" stroke="#28815a" stroke-width="2.7" stroke-linejoin="round" stroke-linecap="round"/><circle id="point" r="4" fill="#28815a" visibility="hidden"/></svg></section>
<div class="note">Calibration is provisional: dry reference 2791, wet reference 988. This is a relative index, not an absolute soil water percentage. Calibrate for your soil and plant before relying on watering advice.</div><div class="bottom"><span>PlantCare &middot; Local IoT dashboard</span><span>Data source: ESP32 /api/moisture</span></div>
</main><script>
const $=id=>document.getElementById(id);let history=[],lastSample=null,lastUptime=null;
function connection(ok){$('connection').className='pill '+(ok?'online':'offline');$('connectionText').textContent=ok?'ESP32 connected':'ESP32 offline';}
function draw(){const p=history.map((v,i)=>[history.length===1?588:40+i*548/(history.length-1),175-v*1.6]);$('line').setAttribute('points',p.map(x=>x.join(',')).join(' '));$('area').setAttribute('d',p.length>1?'M'+p[0][0]+' 175 L'+p.map(x=>x.join(' ')).join(' L')+' L'+p[p.length-1][0]+' 175 Z':'');if(p.length){const end=p[p.length-1];$('point').setAttribute('cx',end[0]);$('point').setAttribute('cy',end[1]);$('point').setAttribute('visibility','visible');}$('count').textContent=history.length+' readings';}
function render(d){const m=d.moisture;const dry=d.status==='DRY',wet=d.status==='WET';const color=dry?'#bf7b2b':wet?'#397fa4':'#28815a';$('moisture').textContent=m.toFixed(1)+'%';$('condition').textContent=dry?'Dry soil':wet?'Wet soil':'Moderate soil';$('ring').style.stroke=color;$('ring').style.strokeDashoffset=477.52*(1-m/100);$('raw').textContent=d.raw;$('action').className='card action '+(dry?'dry':wet?'wet':'');$('recommendation').textContent=dry?'Water the plant':wet?'Do not water':'No watering needed';$('description').textContent=dry?'The moisture index is below the prototype watering threshold.':wet?'The moisture index is high. Avoid adding more water.':'The moisture index is within the prototype target range.';if(lastUptime!==null&&d.uptime<lastUptime){history=[];lastSample=null;}lastUptime=d.uptime;if(d.sample!==lastSample){lastSample=d.sample;history.push(m);if(history.length>60)history.shift();draw();$('updated').textContent=new Date().toLocaleTimeString();}}
async function poll(){const ctrl=new AbortController();const timeout=setTimeout(()=>ctrl.abort(),3500);try{const res=await fetch('/api/moisture',{cache:'no-store',signal:ctrl.signal});if(!res.ok)throw Error('HTTP');const d=await res.json();if(!Number.isFinite(d.moisture)||!Number.isFinite(d.raw)||!Number.isFinite(d.sample)||!['DRY','MODERATE','WET'].includes(d.status))throw Error('Invalid data');render(d);connection(true);}catch(e){connection(false);$('action').className='card action unknown';$('recommendation').textContent='Connection lost';$('description').textContent='Check Wi-Fi and ESP32 power. The displayed readings may be stale.';$('condition').textContent='Not live';}finally{clearTimeout(timeout);setTimeout(poll,2000);}}poll();
</script></body></html>
)PLANTHTML";

const char* soilStatus() {
  if (moisture < 30.0f) return "DRY";
  if (moisture < 60.0f) return "MODERATE";
  return "WET";
}

void readSensor() {
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogRead(SENSOR_PIN);
    delay(3);
  }
  rawValue = (sum + 8) / 16;
  // Keep the original 12-bit ADC reference settings.
  moisture = constrain((DRY_VALUE - rawValue) * 100.0f / (DRY_VALUE - WET_VALUE), 0.0f, 100.0f);
  sampleId++;
  lastSample = millis();
  Serial.printf("Raw: %d | Moisture index: %.1f%% | %s\n", rawValue, moisture, soilStatus());
}

void setup() {
  Serial.begin(115200);
  pinMode(SENSOR_PIN, INPUT);
  analogReadResolution(12);
  bool connected = false;
  if (WIFI_SSID[0] != '\0') {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Connecting to Wi-Fi");
    unsigned long started = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - started < 15000) {
      delay(300); Serial.print(".");
    }
    connected = WiFi.status() == WL_CONNECTED;
    Serial.println();
  }
  if (connected) {
    Serial.print("Dashboard: http://"); Serial.println(WiFi.localIP());
  } else {
    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP(AP_SSID, AP_PASSWORD)) {
      Serial.println("Could not start PlantCare Wi-Fi. Restart ESP32.");
    } else {
      Serial.print("Connect to Wi-Fi: "); Serial.println(AP_SSID);
      Serial.print("Dashboard: http://"); Serial.println(WiFi.softAPIP());
    }
  }
  readSensor();
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8", PAGE);
  });
  server.on("/api/moisture", HTTP_GET, []() {
    char json[200];
    snprintf(json, sizeof(json), "{\"raw\":%d,\"moisture\":%.2f,\"status\":\"%s\",\"sample\":%lu,\"uptime\":%lu}", rawValue, moisture, soilStatus(), sampleId, millis());
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", json);
  });
  server.begin();
  Serial.println("PlantCare web server started.");
}

void loop() {
  server.handleClient();
  if (millis() - lastSample >= INTERVAL) readSensor();
  delay(2);
}
