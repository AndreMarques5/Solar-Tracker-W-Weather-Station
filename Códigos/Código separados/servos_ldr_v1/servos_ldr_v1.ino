// Código Comentado sobre apenas o controlo dos Servos de acordo com os LDR
// De modo a explicar cada função e o raciocinio do movimento do Solar Tracker
// Notas: Ambos os Servos são de posição, e neste caso, de 180º
//


#include <ESP32Servo.h>  // Biblioteca de controlo de servos para ESP32

// ---------- Servos e LDRs (Solar Tracker) ----------
Servo horizontal;              // Objeto para o servo do movimento horizontal
int servohori = 90;            // Ângulo inicial do servo horizontal
int servohoriLimitHigh = 175;  // Limite máximo de ângulo para não forçar o mecanismo
int servohoriLimitLow = 5;     // Limite mínimo de ângulo para não forçar o mecanismo

Servo vertical;                // Objeto para o servo do movimento vertical
int servovert = 90;            // Ângulo inicial do servo vertical
int servovertLimitHigh = 175;  // Limite máximo do eixo vertical
int servovertLimitLow = 5;     // Limite mínimo do eixo vertical

// Pinos analógicos dos 4 LDRs  (lê valores de 0 a 4095, como esp 32 trabalha com 12 bits 2^12= 4096-1)
int ldrTopLeft = 2;      // LDR superior esquerdo no pino GPIO 02
int ldrTopRight = 3;     // LDR superior direito no pino GPIO 03
int ldrBottomRight = 5;  // LDR inferior direito no pino GPIO 05
int ldrBottomLeft = 4;   // LDR inferior esquerdo no pino GPIO 04

unsigned long ultimoTempoTracker = 0;  // Guarda o instante (ms) da última atualização do Solar Tracker



void configurarTracker() {
  horizontal.attach(22);        // Associa o servo horizontal ao GPIO22
  vertical.attach(23);          // Associa o servo vertical ao GPIO23
  horizontal.write(servohori);  // Posiciona o servo horizontal a 90° no arranque
  vertical.write(servovert);    // Posiciona o servo vertical a 90° no arranque
  delay(2500);                  // Aguarda 2,5 s para os servos chegarem à posição inicial

  //Nota: No arranque mesmo que os servos se posicionem ambos em 90º, na prática pode não parecer
  //ou seja, em caso de movimentação com as mão do topo ou da base, os limites na prática irão ser sempre diferentes
  //mesmo que para os servos seja sempre igual
}


void cicloTracker() {
  atualizarTracker();  // Verifica e ajusta os servos
}

void atualizarTracker() {
  int dtime = 10;                                                    // Intervalo mínimo entre atualizações: 10 ms
  if (millis() - ultimoTempoTracker < (unsigned long)dtime) return;  // Sai se ainda não passaram 10 ms
  ultimoTempoTracker = millis();                                     // atualiza o ultima interação como a atual

  // Lê a luminosidade atual de cada canto (0 = sem luz, 4095 = luz máxima)
  int tl = analogRead(ldrTopLeft);      // Superior esquerdo
  int tr = analogRead(ldrTopRight);     // Superior direito
  int br = analogRead(ldrBottomRight);  // Inferior direito
  int bl = analogRead(ldrBottomLeft);   // Inferior esquerdo

  int tol = 360;  // Zona morta/ Tolerancia: diferença mínima de luz para mexer o servo e evitar que esteja sempre a tremer

  // Médias de luz por zona/lado
  int avt = (tl + tr) / 2;  // Média de cima (Top)
  int avd = (bl + br) / 2;  // Média de baixo (Down)
  int avl = (tl + bl) / 2;  // Média da esquerda (Left)
  int avr = (tr + br) / 2;  // Média da direita (Right)

  // Diferenças entre lados opostos
  int dvert = avt - avd;   // Positivo = mais luz em cima; negativo = mais luz em baixo
  int dhoriz = avl - avr;  // Positivo = mais luz à esquerda; negativo = mais luz à direita

  // ── Eixo vertica l──
  if (abs(dvert) > tol) {                                                  // Só move se a diferença passar a tolerância (em valor absoluto(abs))
    if (avt > avd) {                                                       // se houver mais luz em cima
      servovert = --servovert;                                             //diminui o ângulo em 1°
      if (servovert < servovertLimitLow) servovert = servovertLimitLow;    // Para no limite mínimo (5°)
    } else {                                                               //Mais luz em baixo
      servovert = ++servovert;                                             //aumenta o ângulo em 1°
      if (servovert > servovertLimitHigh) servovert = servovertLimitHigh;  // Para no limite máximo (175°)
    }
    vertical.write(servovert);  // Atualiza o ângulo para o servo vertical
  }

  // ── Eixo horizontal──
  if (abs(dhoriz) > tol) {                                                 // Novamente Só move se a diferença passar a tolerância (em valor absoluto), usando a função abs
    if (avl > avr) {                                                       // Mais luz à esquerda:
      servohori = ++servohori;                                             //Aumenta o ângulo em 1°
      if (servohori > servohoriLimitHigh) servohori = servohoriLimitHigh;  // Para no limite máximo (175°)
    } else {                                                               // Mais luz à direita:
      servohori = --servohori;                                             // Diminui o ângulo em 1°
      if (servohori < servohoriLimitLow) servohori = servohoriLimitLow;    // Para no limite mínimo (5°)
    }
    horizontal.write(servohori);  // Atualiza o ângulo para o servo horizontal
  }
}

void setup() {
  configurarTracker();
}

void loop() {
  cicloTracker();
}
