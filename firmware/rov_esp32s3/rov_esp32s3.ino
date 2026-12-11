/*
 * Underwater ROV - ESP32-S3 main controller
 *
 * - Hosts a Wi-Fi web dashboard: live sensor graphs + Forward/Back/Left/Right/Stop
 * - Reads BMP280 (pressure, temperature), DHT11 (humidity), HC-SR04 (distance)
 * - Drives 4 x 12 V DC thrusters through 2 x L298N
 *     Thrusters 1-2 : forward / backward
 *     Thrusters 3-4 : left / right
 *
 * Libraries: Adafruit BMP280, DHT sensor library (Adafruit)
 */
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_BMP280.h>
#include <DHT.h>

// ---------------- Wi-Fi ----------------
// Leave STA_SSID empty to run as an access point ("ROV-Control" / "rov12345")
const char *STA_SSID = "";
const char *STA_PASS = "";
const char *AP_SSID  = "ROV-Control";
const char *AP_PASS  = "rov12345";

// ---------------- Pins ----------------
// L298N #1 : forward/backward thrusters
const int T1_IN1 = 4,  T1_IN2 = 5,  T1_EN = 6;
const int T2_IN1 = 7,  T2_IN2 = 15, T2_EN = 16;
// L298N #2 : left/right thrusters
const int T3_IN1 = 17, T3_IN2 = 18, T3_EN = 8;
const int T4_IN1 = 3,  T4_IN2 = 46, T4_EN = 9;
// Sensors
const int DHT_PIN = 10;
const int TRIG = 11, ECHO = 12;
const int SDA_PIN = 13, SCL_PIN = 14;   // BMP280 (I2C)
const int LED_STRIP = 21;

// ---------------- Objects ----------------
WebServer server(80);
Adafruit_BMP280 bmp;
DHT dht(DHT_PIN, DHT11);
bool bmpOk = false;

int speedPwm = 200;                     // 0-255
const float SURFACE_PRESSURE_HPA = 1013.25;

struct Thruster { int in1, in2, en; };
Thruster thrusters[4] = {
  {T1_IN1, T1_IN2, T1_EN}, {T2_IN1, T2_IN2, T2_EN},
  {T3_IN1, T3_IN2, T3_EN}, {T4_IN1, T4_IN2, T4_EN}
};

// dir: 1 forward, -1 reverse, 0 stop
void setThruster(int i, int dir, int pwm) {
  digitalWrite(thrusters[i].in1, dir > 0);
  digitalWrite(thrusters[i].in2, dir < 0);
  analogWrite(thrusters[i].en, dir == 0 ? 0 : pwm);
}

void move(const String &cmd) {
  if (cmd == "forward")       { setThruster(0, 1, speedPwm);  setThruster(1, 1, speedPwm);  setThruster(2, 0, 0); setThruster(3, 0, 0); }
  else if (cmd == "backward") { setThruster(0, -1, speedPwm); setThruster(1, -1, speedPwm); setThruster(2, 0, 0); setThruster(3, 0, 0); }
  else if (cmd == "left")     { setThruster(0, 0, 0); setThruster(1, 0, 0); setThruster(2, -1, speedPwm); setThruster(3, 1, speedPwm); }
  else if (cmd == "right")    { setThruster(0, 0, 0); setThruster(1, 0, 0); setThruster(2, 1, speedPwm);  setThruster(3, -1, speedPwm); }
  else                        { for (int i = 0; i < 4; i++) setThruster(i, 0, 0); }
}

float readDistanceCm() {
  digitalWrite(TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  long d = pulseIn(ECHO, HIGH, 30000);
  return d == 0 ? -1 : d / 58.0;
}

// ---------------- Web page ----------------
const char PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>ROV Control</title>
<style>
body{background:#000;color:#0f0;font-family:Arial;margin:0;padding:12px}
.wrap{display:flex;flex-wrap:wrap;gap:20px}
canvas{border:1px solid #0a0;background:#010}
.btn{width:80px;height:80px;border-radius:50%;background:#0f0;color:#000;border:none;font-weight:bold;margin:6px;font-size:14px}
.pad{display:grid;grid-template-columns:repeat(3,90px);justify-items:center}
#vals{margin-top:8px;color:#9f9}
</style></head><body>
<div class="wrap">
 <div><h3>Sensor Graphs (Live Updates)</h3>
  <canvas id="t" width="340" height="140"></canvas><br>
  <canvas id="d" width="340" height="140"></canvas>
  <div id="vals"></div></div>
 <div><h3>Motor Controls</h3>
  <div class="pad"><span></span><button class="btn" onclick="go('forward')">FORWARD</button><span></span>
  <button class="btn" onclick="go('left')">LEFT</button><button class="btn" onclick="go('stop')">STOP</button><button class="btn" onclick="go('right')">RIGHT</button>
  <span></span><button class="btn" onclick="go('backward')">BACK</button><span></span></div>
  <p>Speed <input type="range" min="80" max="255" value="200" onchange="fetch('/speed?v='+this.value)"></p></div>
</div>
<script>
const H={t:[],d:[]};
function draw(id,arr,col,label){const c=document.getElementById(id),x=c.getContext('2d');
x.clearRect(0,0,c.width,c.height);x.fillStyle='#9f9';x.fillText(label,8,12);
if(arr.length<2)return;const mn=Math.min(...arr),mx=Math.max(...arr),r=(mx-mn)||1;
x.strokeStyle=col;x.beginPath();arr.forEach((v,i)=>{const px=i*(c.width/(arr.length-1)),py=c.height-10-(v-mn)/r*(c.height-25);i?x.lineTo(px,py):x.moveTo(px,py)});x.stroke();}
function go(c){fetch('/move?c='+c)}
setInterval(async()=>{const s=await (await fetch('/data')).json();
['t','d'].forEach(k=>{H[k].push(k=='t'?s.temp:s.dist);if(H[k].length>60)H[k].shift()});
draw('t',H.t,'#ff0','Temperature (°C)');draw('d',H.d,'#f0f','Distance (cm)');
document.getElementById('vals').innerHTML=`T ${s.temp.toFixed(1)} °C · P ${s.pressure.toFixed(1)} hPa · Depth ${s.depth.toFixed(2)} m · RH ${s.hum.toFixed(0)} % · Dist ${s.dist.toFixed(0)} cm`;},500);
</script></body></html>)HTML";

void handleData() {
  float temp = bmpOk ? bmp.readTemperature() : dht.readTemperature();
  float pressure = bmpOk ? bmp.readPressure() / 100.0 : 0;
  // hydrostatic depth: (P - P0) / (rho * g); 1 hPa = 100 Pa, rho = 1000 kg/m^3
  float depth = bmpOk ? max(0.0f, (pressure - SURFACE_PRESSURE_HPA) * 100.0f / (1000.0f * 9.81f)) : 0;
  float hum = dht.readHumidity();
  float dist = readDistanceCm();
  if (isnan(temp)) temp = 0;
  if (isnan(hum)) hum = 0;

  char json[200];
  snprintf(json, sizeof(json),
           "{\"temp\":%.2f,\"pressure\":%.2f,\"depth\":%.3f,\"hum\":%.1f,\"dist\":%.1f}",
           temp, pressure, depth, hum, dist);
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  for (auto &t : thrusters) {
    pinMode(t.in1, OUTPUT); pinMode(t.in2, OUTPUT); pinMode(t.en, OUTPUT);
  }
  pinMode(TRIG, OUTPUT); pinMode(ECHO, INPUT);
  pinMode(LED_STRIP, OUTPUT); digitalWrite(LED_STRIP, HIGH);
  move("stop");

  Wire.begin(SDA_PIN, SCL_PIN);
  bmpOk = bmp.begin(0x76) || bmp.begin(0x77);
  dht.begin();
  Serial.println(bmpOk ? "BMP280 OK" : "BMP280 not found");

  if (strlen(STA_SSID)) {
    WiFi.begin(STA_SSID, STA_PASS);
    Serial.print("Connecting");
    for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) { delay(250); Serial.print("."); }
    Serial.println();
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Dashboard: http://"); Serial.println(WiFi.localIP());
  } else {
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.print("AP mode, dashboard: http://"); Serial.println(WiFi.softAPIP());
  }

  server.on("/", [] { server.send_P(200, "text/html", PAGE); });
  server.on("/data", handleData);
  server.on("/move", [] { move(server.arg("c")); server.send(200, "text/plain", "OK"); });
  server.on("/speed", [] { speedPwm = constrain(server.arg("v").toInt(), 0, 255); server.send(200, "text/plain", "OK"); });
  server.begin();
}

void loop() {
  server.handleClient();
}
