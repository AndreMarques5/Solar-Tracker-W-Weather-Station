# Solar Tracker com Estação Meteorológica

### v1.4 (André Marques + Diogo Faveiro)

Solar tracker de dois eixos controlado por um ESP32-C6. Quatro módulos LDR
medem a luz em cada quadrante e dois servos de posição orientam os painéis
solares para a zona mais luminosa. Um sensor BME680 mede temperatura,
humidade e pressão atmosférica. Os dados são mostrados num display OLED (com
3 menus, navegados por 2 botões) e numa página web servida pelo próprio
ESP32.


Projeto da cadeira de Projeto I, Licenciatura em Engenharia Eletrotécnica e
de Computadores, Universidade de Coimbra.


## Hardware

- ESP32-C6 DevKit 
- 4 módulos LDR com saída analógica (AO)
- 2 servos de posição
- Sensor BME680 
- Display OLED SSD1306 128x64
- 2 push buttons
- Alimentação: 5 pilhas AA (7,5 V) com módulo de alimentação de breadboard
  

### Ligações (pinout)
| Função | GPIO |
|---|---|
| LDR cima esquerda | 2 |
| LDR cima direita | 3 |
| LDR baixo esquerda | 4 |
| LDR baixo direita | 5 |
| I2C SDA (OLED e BME680) | 6 |
| I2C SCL (OLED e BME680) | 18 |
| Botão esquerdo | 20 |
| Botão direito | 21 |
| Servo horizontal (base) | 22 |
| Servo vertical (topo) | 23 |

> **Atenção:** o diagrama abaixo está desatualizado no SCL (mostra GPIO 8) e
> nos botões (mostra GPIO 7 e 14). Usar os pinos da tabela, que são os do código.

![Diagrama de ligações](doc/Diagrama_Final_Solar_Tracker-1.png)

## Instalação

1. Instalar o [Arduino IDE](https://www.arduino.cc/en/software).
2. Instalar o suporte ESP32: *Tools → Board → Boards Manager* e procurar
   "esp32" (Espressif Systems).
3. Instalar as bibliotecas em *Tools → Manage Libraries*:
   - ESP32Servo
   - Adafruit SSD1306 e Adafruit GFX Library
   - Adafruit BME680 Library (e as dependências que o IDE pedir)
4. Selecionar a placa: *Tools → Board → esp32 → ESP32C6 Dev Module*.
5. Ativar *Tools → USB CDC On Boot → Enabled*.
6. Ligar a placa pela porta USB-C marcada "USB" e escolher a porta em
   *Tools → Port*.

## Notas

- Para programar pelo USB, desligar a alimentação das pilhas.
- Os servos precisam das pilhas. Só com o USB, os dois a mexer podem fazer o ESP32 reiniciar.

## Compilar e carregar

1. Abrir `Códigos/Código Final/solar_tracker_totalv1/solar_tracker_totalv1.ino`.
2. Fazer Upload.


## Utilização

1. Ligar o sistema. O ESP32 cria uma rede Wi-Fi chamada `SolarTracker`; a password é `solar1234`.
2. Ligar o dispositivo a essa rede e abrir `http://192.168.4.1` no browser.
3. Os painéis rodam para a zona com mais luz.
4. No display, os botões navegam entre os menus.

## Estado do projeto

Acabado. Funcional: seguimento da luz, sensor BME680, display com
3 menus, página web e LED a ligar com a energia produzida pelos paineis.
