// Código comentado sobre o Display e o Sensor
// se modo a explicar como os dois trabalham e conjunto
// NOTAS: Este código foi obtido com o uso de Inteligência Artificial
// mas queremos estabelecer que foi feito um estudo de modo a enteder o que o código 
// significa, isto é, foi feito com AI mas não estamos completamente ás cegas com o que está aqui escrito
// 




// ---------- Bibliotecas I2C, Display OLED e Sensor BME680 ----------
#include <Wire.h>               // Comunicação I2C (partilhada pelo OLED e BME680)
#include <Adafruit_GFX.h>       // Funções gráficas base (texto, formas, cursores)
#include <Adafruit_SSD1306.h>   // Driver específico do display OLED SSD1306
#include <Adafruit_BME680.h>    // Driver específico do sensor BME680

const int PIN_SDA = 6;          // GPIO6: linha de dados I2C comum aos dois módulos
const int PIN_SCL = 18;         // GPIO18: linha de relógio I2C comum aos dois módulos

// ---------- Display OLED ----------
const int LARGURA_ECRA  = 128;  // Largura do ecrã OLED em píxeis (128 px)
const int ALTURA_ECRA   = 64;   // Altura do ecrã OLED em píxeis (64 px)
const int ENDERECO_OLED = 0x3C; // Endereço I2C do display OLED (0x3C)
Adafruit_SSD1306 display(LARGURA_ECRA, ALTURA_ECRA, &Wire, -1); 
bool displayOk = false;        

// ---------- Sensor BME680 ----------
const int ENDERECO_BME = 0x76;  // Endereço I2C do BME680
Adafruit_BME680 bme(&Wire);     // Cria objeto do sensor ligado ao barramento Wire
bool bmeOk = false;             // Guarda se o BME680 respondeu no arranque

// ---------- Controlo de tempo e leituras do BME680 ----------
const unsigned long PERIODO_MEDICAO = 3000; // Intervalo entre medições: 3000 ms (3 s)
unsigned long ultimaMedicao = 0;            // Guarda millis() da última tentativa de leitura
unsigned long ultimaLeituraOk = 0;          // Guarda millis() da última leitura válida
bool temLeitura = false;                    // Indica se já existe pelo menos uma leitura válida
unsigned long numLeituras = 0;              // Conta quantas leituras válidas já foram feitas

float temperatura = 0;          // Última temperatura lida em °C
float humidade    = 0;          // Última humidade relativa lida em %
float pressao     = 0;          // Última pressão atmosférica lida em hPa

int menuAtual = 1;              // Menu visível no OLED: 1 = Temp, 2 = Humidade, 3 = Pressão

// ---------- Inicialização do I2C, display e sensor (para setup()) ----------
void iniciarPerifericosI2C() {
  Wire.begin(PIN_SDA, PIN_SCL); // Arranca o barramento I2C nos pinos GPIO6 (SDA) e GPIO18 (SCL)

  displayOk = display.begin(SSD1306_SWITCHCAPVCC, ENDERECO_OLED); // Inicializa o OLED em 0x3C
  if (!displayOk) { // Se o OLED não responder no barramento
    Serial.println("Erro: display nao encontrado"); // Escreve aviso no serial monitor
  } else { // Se o OLED iniciou bem
    display.setTextColor(SSD1306_WHITE); // Define cor do texto a branco
  }

  bmeOk = bme.begin(ENDERECO_BME); // Inicializa o sensor BME680 em 0x76
  if (!bmeOk) { // Se o sensor não responder no barramento
    Serial.println("Erro: BME680 nao encontrado"); // Escreve aviso no serial monitor
  } else { // Se o sensor iniciou bem, configura os parâmetros de medição
    bme.setTemperatureOversampling(BME680_OS_8X);   
    bme.setHumidityOversampling(BME680_OS_2X);      
    bme.setPressureOversampling(BME680_OS_4X);      
    bme.setIIRFilterSize(BME680_FILTER_SIZE_3);    
    bme.setGasHeater(0, 0);                         
  }
}

// ---------- Leitura periódica do BME680 (para loop()) ----------
void lerSensor() {
  if (!bmeOk) return; // Sai logo se o BME680 não foi inicializado
  if (!bme.performReading()) { // Executa medição; se falhar devolve false
    Serial.println("Erro na leitura do sensor"); // Regista falha de leitura
    return; // Sai sem alterar os últimos valores válidos
  }

  temperatura = bme.temperature;          // Lê temperatura em °C
  humidade    = bme.humidity;             // Lê humidade relativa em %
  pressao     = bme.pressure / 100.0;     // Converte pressão de Pa para hPa
  temLeitura  = true;                     // Marca que já há dados válidos
  ultimaLeituraOk = millis();             // Guarda o instante da leitura válida
  numLeituras++;                          // Incrementa o total de leituras feitas
}

// ---------- Desenho do menu no display OLED ----------
void desenharEcra() {
  if (!displayOk) return; // Sai se o display não estiver operacional
  display.clearDisplay(); // Limpa o ecrã na memória (buffer) antes de desenhar

  display.setTextSize(1); // Tamanho de letra pequeno (1x)
  display.setCursor(90, 0); // Posiciona o cursor no topo direito (x=90, y=0)
  display.print(menuAtual); // Mostra o número do menu atual (1, 2 ou 3)
  display.print("/3"); // Mostra o total de menus ("/3")

  switch (menuAtual) { // Seleciona o conteúdo conforme o menu ativo
    case 1: // Ecrã 1: Temperatura
      display.setTextSize(1); // Letra pequena para o título
      display.setCursor(0, 14); // Posiciona à esquerda, linha y=14
      display.println("Temperatura:"); // Escreve o rótulo de temperatura

      display.setTextSize(2); // Letra grande (2x) para o valor
      display.setCursor(0, 32); // Posiciona à esquerda, linha y=32
      display.print(temperatura, 1); // Imprime temperatura com 1 casa decimal
      display.print(" "); // Espaço antes do símbolo
      display.print((char)247); // Imprime o símbolo de grau (°)
      display.println("C"); // Imprime a unidade "C" e muda de linha
      break; // Termina o caso 1

    case 2: // Ecrã 2: Humidade
      display.setTextSize(1); // Letra pequena para o título
      display.setCursor(0, 14); // Posiciona à esquerda, linha y=14
      display.println("Humidade:"); // Escreve o rótulo de humidade

      display.setTextSize(2); // Letra grande (2x) para o valor
      display.setCursor(0, 32); // Posiciona à esquerda, linha y=32
      display.print(humidade, 1); // Imprime humidade com 1 casa decimal
      display.println(" %"); // Imprime a unidade "%" e muda de linha
      break; // Termina o caso 2

    case 3: // Ecrã 3: Pressão
      display.setTextSize(1); // Letra pequena para o título
      display.setCursor(0, 14); // Posiciona à esquerda, linha y=14
      display.println("Pressao:"); // Escreve o rótulo de pressão

      display.setTextSize(2); // Letra grande (2x) para o valor
      display.setCursor(0, 32); // Posiciona à esquerda, linha y=32
      display.print(pressao, 0); // Imprime pressão sem casas decimais
      display.println(" hPa"); // Imprime a unidade "hPa" e muda de linha
      break; // Termina o caso 3
  }

  display.display(); // Envia o buffer completo para o ecrã OLED físico
}