#include <ESP32Servo.h>   // ESP32: era <Servo.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BME680.h>

// ---------- Servos e LDRs (Solar Tracker) ----------
Servo horizontal;          // Horizontal Servo Motor
int servohori          = 90;
int servohoriLimitHigh = 175;
int servohoriLimitLow  = 5;

Servo vertical;            // Vertical Servo Motor
int servovert          = 90;
int servovertLimitHigh = 175;
int servovertLimitLow  = 5;

// LDR module connections
int ldrTopLeft     = 2;    // Top Left LDR      (ESP32: GPIO2, era A0)
int ldrTopRight    = 3;    // Top Right LDR     (ESP32: GPIO3, era A1)
int ldrBottomRight = 5;    // Bottom Right LDR  (ESP32: GPIO5, era A2)
int ldrBottomLeft  = 4;    // Bottom Left LDR   (ESP32: GPIO4, era A3)

unsigned long ultimoTempoTracker = 0;

// ---------- WiFi ----------
const char* WIFI_SSID = "SolarTracker";
const char* WIFI_PASS = "solar1234";               // mínimo 8 caracteres

// ---------- Pinos I2C (OLED e BME680) ----------
const int PIN_SDA = 6;    // GPIO06
const int PIN_SCL = 18;   // GPIO18

// ---------- Pinos dos Botões ----------
// Se ficarem trocados na breadboard, basta trocar o 20 pelo 21
const int PIN_BOTAO_ESQ = 20;  // GPIO20 -> andar para trás
const int PIN_BOTAO_DIR = 21;  // GPIO21 -> andar para a frente

// ---------- Display OLED ----------
const int LARGURA_ECRA  = 128;
const int ALTURA_ECRA   = 64;
const int ENDERECO_OLED = 0x3C;
Adafruit_SSD1306 display(LARGURA_ECRA, ALTURA_ECRA, &Wire, -1);
bool displayOk = false;

// ---------- Sensor BME680 ----------
const int ENDERECO_BME = 0x76;
Adafruit_BME680 bme(&Wire);
bool bmeOk = false;

// ---------- Servidor web ----------
WebServer server(80);

// ---------- Tempo de leitura do sensor ----------
const unsigned long PERIODO_MEDICAO = 3000;   // 3 segundos
unsigned long ultimaMedicao = 0;
unsigned long ultimaLeituraOk = 0;
bool temLeitura = false;

// ---------- Valores medidos ----------
float temperatura = 0;
float humidade    = 0;
float pressao     = 0;

// ---------- Navegação entre menus (1, 2 ou 3) ----------
int menuAtual = 1;

// ---------- Variáveis de debounce dos botões ----------
int estadoEstavelEsq = HIGH;
int ultimaLeituraEsq = HIGH;
unsigned long ultimoTempoDebounceEsq = 0;

int estadoEstavelDir = HIGH;
int ultimaLeituraDir = HIGH;
unsigned long ultimoTempoDebounceDir = 0;

const unsigned long TEMPO_DEBOUNCE = 50;

// ---------- Página web ----------
const char INDEX_HTML[] = R"rawliteral(<!doctype html>
<html lang="pt"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#0d1b2a">
<title>Ambiente</title>
<style>
:root{--bg:#0d1b2a;--bg2:#13283d;--ink:#eaf0f6;--mut:#8da2b8;--line:#22384f;--sun:#ffc857;--sky:#6ec1e4;--ok:#7bd88f;--bad:#ff8a7a}
*{box-sizing:border-box;margin:0;padding:0}
html{background:var(--bg)}
body{font-family:"Avenir Next","Segoe UI",system-ui,-apple-system,Roboto,sans-serif;color:var(--ink);background:linear-gradient(180deg,var(--bg2) 0,var(--bg) 420px);min-height:100vh;padding:max(18px,env(safe-area-inset-top)) 20px max(28px,env(safe-area-inset-bottom))}
main{max-width:520px;margin:0 auto}
header{display:flex;justify-content:space-between;align-items:center}
h1{font-size:19px;font-weight:600}
.conn{display:flex;align-items:center;gap:8px;font-size:13px;color:var(--mut)}
.dot{width:9px;height:9px;border-radius:50%;background:var(--bad)}.dot.on{background:var(--ok)}
.hero{margin:34px 0 8px;text-align:center}
.temp{font-size:clamp(72px,26vw,112px);font-weight:600;line-height:1;color:var(--sun);font-variant-numeric:tabular-nums}
.temp small{font-size:.38em;color:var(--mut);font-weight:500;margin-left:4px}
.lbl{margin-top:8px;font-size:15px;color:var(--mut)}
section{margin-top:30px}
h2{font-size:15px;font-weight:600;color:var(--sky);margin-bottom:4px}
.row{display:flex;justify-content:space-between;align-items:baseline;padding:14px 0;border-bottom:1px solid var(--line)}
.row:last-child{border-bottom:0}
.row .n{color:var(--mut);font-size:15px}
.row .v{font-size:24px;font-weight:600;font-variant-numeric:tabular-nums}
.row .v small{font-size:14px;color:var(--mut);font-weight:500;margin-left:4px}
.meter{height:5px;background:var(--line);border-radius:5px;margin:-6px 0 12px;overflow:hidden}
.meter i{display:block;height:100%;width:0;background:var(--sky);border-radius:5px;transition:width .6s}
.spark{width:100%;height:84px;display:block;margin-top:10px}
.cap{font-size:13px;color:var(--mut);margin-top:6px}
</style></head><body><main>
<header><h1>Ambiente</h1><div class="conn"><span class="dot" id="dot"></span><span id="conn">A ligar…</span></div></header>

<div class="hero"><div class="temp"><span id="t">–</span><small>°C</small></div><div class="lbl">Temperatura</div></div>

<section><h2>Leituras</h2>
<div class="row"><span class="n">Humidade</span><span class="v"><span id="h">–</span><small>%</small></span></div>
<div class="meter"><i id="hb"></i></div>
<div class="row"><span class="n">Pressão</span><span class="v"><span id="p">–</span><small>hPa</small></span></div>
</section>

<section><h2>Temperatura ao longo do tempo</h2>
<svg class="spark" viewBox="0 0 300 80" preserveAspectRatio="none" aria-hidden="true">
<defs><linearGradient id="g" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ffc857" stop-opacity=".45"/><stop offset="1" stop-color="#ffc857" stop-opacity="0"/></linearGradient></defs>
<path id="area" fill="url(#g)" d=""/><polyline id="line" fill="none" stroke="#ffc857" stroke-width="2" stroke-linejoin="round" vector-effect="non-scaling-stroke" points=""/>
</svg>
<div class="cap" id="cap">Últimas leituras</div>
</section>

<section><h2>Sistema</h2>
<div class="row"><span class="n">Última leitura</span><span class="v" id="age">–</span></div>
<div class="row"><span class="n">Telemóveis ligados</span><span class="v" id="cl">–</span></div>
<div class="row"><span class="n">Ligado há</span><span class="v" id="up">–</span></div>
</section>
</main>
<script>
const $=i=>document.getElementById(i);
let hist=[],fails=0;
function fmtUp(s){const m=Math.floor(s/60);return m<60?m+" min":Math.floor(m/60)+" h "+(m%60)+" min"}
function draw(){
 if(hist.length<2)return;
 const mn=Math.min(...hist),mx=Math.max(...hist),r=Math.max(mx-mn,0.5),n=hist.length;
 const pts=hist.map((v,i)=>[(i*300/(n-1)).toFixed(1),(74-(v-mn)/r*66).toFixed(1)]);
 const l=pts.map(p=>p.join(",")).join(" ");
 $("line").setAttribute("points",l);
 $("area").setAttribute("d","M"+pts[0].join(",")+"L"+l.replace(/ /g,"L")+"L300,80L0,80Z");
 $("cap").textContent="Mínimo "+mn.toFixed(1)+" °C · máximo "+mx.toFixed(1)+" °C";
}
function render(d){
 $("dot").className="dot on";$("conn").textContent="Ligado";
 if(d.ok){
  $("t").textContent=d.t.toFixed(1);$("h").textContent=d.h.toFixed(1);$("hb").style.width=d.h+"%";$("p").textContent=d.p.toFixed(0);
  $("age").textContent=d.age+" s";
  if(d.fresh){hist.push(d.t);if(hist.length>60)hist.shift();draw();}
 }else{$("conn").textContent="Sensor BME680 sem dados"}
 $("cl").textContent=d.cl;$("up").textContent=fmtUp(d.up);
}
let last=-1;
async function tick(){
 try{const r=await fetch("/data",{cache:"no-store"});const d=await r.json();
  d.fresh=(d.n!==last);last=d.n;render(d);fails=0}
 catch(e){if(++fails>2){$("dot").className="dot";$("conn").textContent="Sem ligação"}}
 setTimeout(tick,2000);
}
tick();
</script></body></html>)rawliteral";

// ---------- Servidor web: funções ----------
unsigned long numLeituras = 0;

void handleRoot() {
  server.send(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleData() {
  char buf[200];
  long idade = temLeitura ? (long)((millis() - ultimaLeituraOk) / 1000UL) : -1;
  snprintf(buf, sizeof buf,
           "{\"ok\":%d,\"t\":%.1f,\"h\":%.1f,\"p\":%.1f,\"age\":%ld,\"n\":%lu,\"cl\":%d,\"up\":%lu}",
           temLeitura ? 1 : 0, temperatura, humidade, pressao, idade, numLeituras,
           WiFi.softAPgetStationNum(), millis() / 1000UL);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", buf);
}

void setup() {
  Serial.begin(115200);

  // Configurar servos do Solar Tracker
  horizontal.attach(22);   // Horizontal servo on pin 22 (ESP32: era 3)
  vertical.attach(23);     // Vertical servo on pin 23   (ESP32: era 13)
  horizontal.write(servohori);
  vertical.write(servovert);
  delay(2500);

  Wire.begin(PIN_SDA, PIN_SCL);

  // Configurar botões com resistência pull-up interna (LOW quando premido)
  pinMode(PIN_BOTAO_ESQ, INPUT_PULLUP);
  pinMode(PIN_BOTAO_DIR, INPUT_PULLUP);

  // Iniciar o display (se falhar, o site continua a funcionar)
  displayOk = display.begin(SSD1306_SWITCHCAPVCC, ENDERECO_OLED);
  if (!displayOk) Serial.println("Erro: display nao encontrado");

  // Iniciar o sensor (se falhar, o site mostra "sem dados")
  bmeOk = bme.begin(ENDERECO_BME);
  if (!bmeOk) {
    Serial.println("Erro: BME680 nao encontrado");
  } else {
    bme.setTemperatureOversampling(BME680_OS_8X);
    bme.setHumidityOversampling(BME680_OS_2X);
    bme.setPressureOversampling(BME680_OS_4X);
    bme.setIIRFilterSize(BME680_FILTER_SIZE_3);
    bme.setGasHeater(0, 0);
  }

  if (displayOk) display.setTextColor(SSD1306_WHITE);

  // WiFi do ESP32 + servidor web
  WiFi.mode(WIFI_AP);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.softAP(WIFI_SSID, WIFI_PASS);
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();
  Serial.print("Abre no telemovel: http://");
  Serial.println(WiFi.softAPIP());

  // Primeira leitura e desenho inicial (Menu 1)
  lerSensor();
  desenharEcra();
}

void loop() {
  server.handleClient();

  // 1. Verificar os botões continuamente com debounce completo
  verificarBotoes();

  // 2. Atualizar os valores do sensor a cada 3 segundos
  if (millis() - ultimaMedicao >= PERIODO_MEDICAO) {
    ultimaMedicao = millis();
    lerSensor();
    desenharEcra();
  }

  // 3. Atualizar os LDRs e servos do Solar Tracker a cada 10 ms
  atualizarTracker();
}

void atualizarTracker() {
  int dtime = 10;
  if (millis() - ultimoTempoTracker < (unsigned long)dtime) return;
  ultimoTempoTracker = millis();

  int tl = analogRead(ldrTopLeft);     // Top Left
  int tr = analogRead(ldrTopRight);    // Top Right
  int br = analogRead(ldrBottomRight); // Bottom Right
  int bl = analogRead(ldrBottomLeft);  // Bottom Left

  int tol   = 360;  // Tolerance — increase to reduce jitter (ESP32: ADC 0-4095, era 90)

  // Axis averages
  int avt = (tl + tr) / 2;   // Top average
  int avd = (bl + br) / 2;   // Bottom average
  int avl = (tl + bl) / 2;   // Left average
  int avr = (tr + br) / 2;   // Right average

  int dvert  = avt - avd;    // Top-bottom difference
  int dhoriz = avl - avr;    // Left-right difference

  // ── Vertical axis (REVERSED for this mechanism) ─────
  if (abs(dvert) > tol) {
    if (avt > avd) {
      servovert = --servovert;
      if (servovert < servovertLimitLow) servovert = servovertLimitLow;
    } else {
      servovert = ++servovert;
      if (servovert > servovertLimitHigh) servovert = servovertLimitHigh;
    }
    vertical.write(servovert);
  }

  // ── Horizontal axis (REVERSED for this mechanism) ───
  if (abs(dhoriz) > tol) {
    if (avl > avr) {
      servohori = ++servohori;
      if (servohori > servohoriLimitHigh) servohori = servohoriLimitHigh;
    } else {
      servohori = --servohori;
      if (servohori < servohoriLimitLow) servohori = servohoriLimitLow;
    }
    horizontal.write(servohori);
  }
}

void verificarBotoes() {
  int leituraEsq = digitalRead(PIN_BOTAO_ESQ);
  int leituraDir = digitalRead(PIN_BOTAO_DIR);

  // --- Botão Esquerda (andar para trás: 3 -> 2 -> 1 -> 3) ---
  if (leituraEsq != ultimaLeituraEsq) {
    ultimoTempoDebounceEsq = millis();
  }

  if ((millis() - ultimoTempoDebounceEsq) > TEMPO_DEBOUNCE) {
    if (leituraEsq != estadoEstavelEsq) {
      estadoEstavelEsq = leituraEsq;

      if (estadoEstavelEsq == LOW) {
        menuAtual--;
        if (menuAtual < 1) {
          menuAtual = 3;
        }
        desenharEcra();
      }
    }
  }
  ultimaLeituraEsq = leituraEsq;

  // --- Botão Direita (andar para a frente: 1 -> 2 -> 3 -> 1) ---
  if (leituraDir != ultimaLeituraDir) {
    ultimoTempoDebounceDir = millis();
  }

  if ((millis() - ultimoTempoDebounceDir) > TEMPO_DEBOUNCE) {
    if (leituraDir != estadoEstavelDir) {
      estadoEstavelDir = leituraDir;

      if (estadoEstavelDir == LOW) {
        menuAtual++;
        if (menuAtual > 3) {
          menuAtual = 1;
        }
        desenharEcra();
      }
    }
  }
  ultimaLeituraDir = leituraDir;
}

void lerSensor() {
  if (!bmeOk) return;
  if (!bme.performReading()) {
    Serial.println("Erro na leitura do sensor");
    return;
  }

  temperatura = bme.temperature;
  humidade    = bme.humidity;
  pressao     = bme.pressure / 100.0;
  temLeitura = true;
  ultimaLeituraOk = millis();
  numLeituras++;
}

void desenharEcra() {
  if (!displayOk) return;
  display.clearDisplay();

  // Indicador discreto do menu no topo direito
  display.setTextSize(1);
  display.setCursor(90, 0);
  display.print(menuAtual);
  display.print("/3");

  // Mostrar apenas a grandeza do menu selecionado
  switch (menuAtual) {
    case 1:
      display.setTextSize(1);
      display.setCursor(0, 14);
      display.println("Temperatura:");

      display.setTextSize(2);
      display.setCursor(0, 32);
      display.print(temperatura, 1);
      display.print(" ");
      display.print((char)247); // símbolo de grau
      display.println("C");
      break;

    case 2:
      display.setTextSize(1);
      display.setCursor(0, 14);
      display.println("Humidade:");

      display.setTextSize(2);
      display.setCursor(0, 32);
      display.print(humidade, 1);
      display.println(" %");
      break;

    case 3:
      display.setTextSize(1);
      display.setCursor(0, 14);
      display.println("Pressao:");

      display.setTextSize(2);
      display.setCursor(0, 32);
      display.print(pressao, 0);
      display.println(" hPa");
      break;
  }

  display.display();
}