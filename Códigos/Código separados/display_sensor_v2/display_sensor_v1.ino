#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BME680.h>

// ---------- Pinos I2C (confirmados na montagem) ----------
const int PIN_SDA = 6;   // GPIO06
const int PIN_SCL = 18;   // GPIO08

// ---------- Display OLED ----------
const int LARGURA_ECRA  = 128;
const int ALTURA_ECRA   = 64;
const int ENDERECO_OLED = 0x3C;
Adafruit_SSD1306 display(LARGURA_ECRA, ALTURA_ECRA, &Wire, -1);

// ---------- Sensor BME680 ----------
const int ENDERECO_BME = 0x76;    // confirmado pelo scanner I2C
Adafruit_BME680 bme(&Wire);

// ---------- Tempo ----------
const unsigned long PERIODO_MEDICAO = 3000;   // 3 segundos
unsigned long ultimaMedicao = 0;

// ---------- Valores medidos ----------
float temperatura = 0;   // graus Celsius
float humidade    = 0;   // percentagem
float pressao     = 0;   // hPa

void setup() {
  Serial.begin(9600);
  Wire.begin(PIN_SDA, PIN_SCL);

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
  bme.setGasHeater(0, 0);   // desligar o aquecedor de gás

  display.setTextColor(SSD1306_WHITE);

  Serial.println("Sensor e display prontos");
  medirEMostrar();
}

void loop() {
  // A cada 3 segundos, medir e atualizar o ecrã
  if (millis() - ultimaMedicao >= PERIODO_MEDICAO) {
    ultimaMedicao = millis();
    medirEMostrar();
  }
}

// Faz uma medição, imprime no Serial Monitor e desenha no display
void medirEMostrar() {
  if (!bme.performReading()) {
    Serial.println("Erro na leitura do sensor");
    return;
  }

  temperatura = bme.temperature;
  humidade    = bme.humidity;
  pressao     = bme.pressure / 100.0;   // Pa -> hPa

  Serial.print("Temp: ");     Serial.print(temperatura);
  Serial.print(" C | Hum: "); Serial.print(humidade);
  Serial.print(" % | Pres: "); Serial.print(pressao);
  Serial.println(" hPa");

  desenharEcra();
}

void desenharEcra() {
  display.clearDisplay();

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Estacao Meteo");

  display.setTextSize(2);
  display.setCursor(0, 14);
  display.print(temperatura, 1);
  display.print((char)247);   // simbolo de grau
  display.println("C");

  display.setCursor(0, 32);
  display.print(humidade, 0);
  display.println(" %");

  display.setCursor(0, 50);
  display.setTextSize(1);
  display.print(pressao, 0);
  display.println(" hPa");

  display.display();
}