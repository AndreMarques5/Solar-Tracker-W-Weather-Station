#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BME680.h>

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

// ---------- Sensor BME680 ----------
const int ENDERECO_BME = 0x76;
Adafruit_BME680 bme(&Wire);

// ---------- Tempo de leitura do sensor ----------
const unsigned long PERIODO_MEDICAO = 3000;   // 3 segundos
unsigned long ultimaMedicao = 0;

// ---------- Valores medidos ----------
float temperatura = 0;
float humidade    = 0;
float pressao     = 0;

// ---------- Navegação entre menus (1, 2 ou 3) ----------
int menuAtual = 1;

// ---------- Variáveis de debounce dos botões ----------
int estadoEstavelEsq = HIGH;   // estado confirmado após estabilizar
int ultimaLeituraEsq = HIGH;   // última leitura instantânea do pino
unsigned long ultimoTempoDebounceEsq = 0;

int estadoEstavelDir = HIGH;   // estado confirmado após estabilizar
int ultimaLeituraDir = HIGH;   // última leitura instantânea do pino
unsigned long ultimoTempoDebounceDir = 0;

const unsigned long TEMPO_DEBOUNCE = 50; // 50 ms para filtrar o ressalto mecânico

void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL);

  // Configurar botões com resistência pull-up interna (LOW quando premido)
  pinMode(PIN_BOTAO_ESQ, INPUT_PULLUP);
  pinMode(PIN_BOTAO_DIR, INPUT_PULLUP);

  // Iniciar o display
  if (!display.begin(SSD1306_SWITCHCAPVCC, ENDERECO_OLED)) {
    Serial.println("Erro: display nao encontrado");
    while (true) {
      delay(1000);
    }
  }

  // Iniciar o sensor
  if (!bme.begin(ENDERECO_BME)) {
    Serial.println("Erro: BME680 nao encontrado");
    while (true) {
      delay(1000);
    }
  }

  // Configurar o sensor
  bme.setTemperatureOversampling(BME680_OS_8X);
  bme.setHumidityOversampling(BME680_OS_2X);
  bme.setPressureOversampling(BME680_OS_4X);
  bme.setIIRFilterSize(BME680_FILTER_SIZE_3);
  bme.setGasHeater(0, 0);

  display.setTextColor(SSD1306_WHITE);

  // Primeira leitura e desenho inicial (Menu 1)
  lerSensor();
  desenharEcra();
}

void loop() {
  // 1. Verificar os botões continuamente com debounce completo
  verificarBotoes();

  // 2. Atualizar os valores do sensor a cada 3 segundos
  if (millis() - ultimaMedicao >= PERIODO_MEDICAO) {
    ultimaMedicao = millis();
    lerSensor();
    desenharEcra();
  }
}

void verificarBotoes() {
  int leituraEsq = digitalRead(PIN_BOTAO_ESQ);
  int leituraDir = digitalRead(PIN_BOTAO_DIR);

  // --- Botão Esquerda (andar para trás: 3 -> 2 -> 1 -> 3) ---
  // Sempre que o sinal oscilar (ao carregar ou ao largar), reinicia o temporizador
  if (leituraEsq != ultimaLeituraEsq) {
    ultimoTempoDebounceEsq = millis();
  }

  // Só aceita o novo estado se permanecer estável durante 50 ms
  if ((millis() - ultimoTempoDebounceEsq) > TEMPO_DEBOUNCE) {
    if (leituraEsq != estadoEstavelEsq) {
      estadoEstavelEsq = leituraEsq;

      // Executa a ação apenas na transição confirmada para LOW (botão premido)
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
  if (!bme.performReading()) {
    Serial.println("Erro na leitura do sensor");
    return;
  }

  temperatura = bme.temperature;
  humidade    = bme.humidity;
  pressao     = bme.pressure / 100.0;
}

void desenharEcra() {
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