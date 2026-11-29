#include <ESP32Servo.h>

#define LDR_DIREITA  4
#define LDR_ESQUERDA 5
#define SERVO_PIN    2

Servo servo360;

const int PARADO = 90;            
const int VEL_DIREITA  = 18;      
const int VEL_ESQUERDA = 12;      

const int LIMITE_ARRANQUE = 200;  
const int LIMITE_PARAGEM  = 80;   
const unsigned long PAUSA_MEDICAO = 20;  
const unsigned long PAUSA_REPOUSO = 300; 
const bool MAIS_LUZ_VALOR_BAIXO = true;

const bool ACIMA_DE_90_E_ANTI_HORARIO = false;

bool aCorrigir = false;
bool ligado = false;

int lerLDR(int pino) {
  long soma = 0;
  for (int i = 0; i < 16; i++) {
    soma += analogRead(pino);
    delay(1);
  }
  int valor = soma / 16;
  if (MAIS_LUZ_VALOR_BAIXO) valor = 4095 - valor;
  return valor;
}

int diferencaLuz() {
  return lerLDR(LDR_DIREITA) - lerLDR(LDR_ESQUERDA);  
}

void rodar(bool paraDireita) {
  if (!ligado) {
    servo360.attach(SERVO_PIN, 500, 2400);
    ligado = true;
  }
  
  bool acima = (paraDireita == ACIMA_DE_90_E_ANTI_HORARIO);
  int vel = paraDireita ? VEL_DIREITA : VEL_ESQUERDA;
  servo360.write(acima ? PARADO + vel : PARADO - vel);
}

void parar() {
  if (ligado) {
    servo360.write(PARADO);
    delay(100);
    servo360.detach();
    ligado = false;
  }
}

void setup() {
  Serial.begin(115200);
  servo360.setPeriodHertz(50);
}

void loop() {
  int dif = diferencaLuz();

  if (!aCorrigir && abs(dif) > LIMITE_ARRANQUE) aCorrigir = true;
  if (aCorrigir && abs(dif) < LIMITE_PARAGEM)   aCorrigir = false;

  Serial.print("Dif: ");
  Serial.print(dif);
  Serial.println(aCorrigir ? " | a corrigir" : " | parado");

  if (aCorrigir) {
    rodar(dif > 0);
    delay(PAUSA_MEDICAO);
  } else {
    parar();
    delay(PAUSA_REPOUSO);
  }
}
}
