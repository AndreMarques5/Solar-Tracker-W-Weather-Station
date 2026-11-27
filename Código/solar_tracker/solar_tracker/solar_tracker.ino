#include <ESP32Servo.h>

#define LDR_DIREITA  4
#define LDR_ESQUERDA 5
#define SERVO_PIN    2

Servo servo360;

const int PARADO = 90;            // valor que pára o servo (o que descobriste no teste)

// Velocidade em cada sentido (diferença em relação a PARADO).
// Sobe o valor do lado que dá soluços, até rodar de forma contínua.
const int VEL_DIREITA  = 18;      // anti-horário (lado com soluços: sobe este)
const int VEL_ESQUERDA = 12;      // horário

const int LIMITE_ARRANQUE = 200;  // diferença para começar a corrigir
const int LIMITE_PARAGEM  = 80;   // diferença para considerar equilibrado
const unsigned long PAUSA_MEDICAO = 20;  // ms entre medições enquanto corrige
const unsigned long PAUSA_REPOUSO = 300; // ms entre medições quando parado
const bool MAIS_LUZ_VALOR_BAIXO = true;

// write(acima de 90) gira em anti-horário? (resultado do teste)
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
  return lerLDR(LDR_DIREITA) - lerLDR(LDR_ESQUERDA);  // positivo = mais luz à direita
}

void rodar(bool paraDireita) {
  if (!ligado) {
    servo360.attach(SERVO_PIN, 500, 2400);
    ligado = true;
  }
  // direita = anti-horário, esquerda = horário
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
