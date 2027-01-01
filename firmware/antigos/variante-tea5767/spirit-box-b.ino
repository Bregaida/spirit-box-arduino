/*
  Spirit box - configuracao B com display
  ----------------------------------------
  Arduino Nano + TEA5767 + caixa de som ativa + OLED SSD1306 0.96" I2C
  + DS18B20 + antena de EMF + antena capacitiva (REM pod).
  O PIR e opcional: se nao houver nada em D7 o sketch detecta e some com a
  linha MOV.

  O radio varre a banda de FM sem parar e o audio sai pelo jack P2 do proprio
  modulo, direto para a caixa de som. Os sensores aparecem no display, cada um
  com o nome do que realmente mede.

  NENHUM SENSOR AQUI DETECTA ESPIRITO. O que cada linha mostra:
    EMF  - campo eletrico de 60 Hz captado por um fio. Fiacao, fonte, celular.
    REM  - capacitancia da antena. Sobe quando um corpo se aproxima dela.
    TEMP - temperatura do ar no DS18B20, +-0.5 C.
    MOV  - infravermelho passivo: calor corporal em movimento.
  O REM e exatamente o principio do "REM pod" comercial. Aproxime a propria mao
  e veja o numero subir: e a demonstracao mais barata de por que ele nao prova
  nada.

  BIBLIOTECAS (Gerenciador de Bibliotecas da IDE)
    U8g2                 - olikraus
    OneWire              - Paul Stoffregen
    DallasTemperature    - Miles Burton

  LIGACOES
    Tudo em 5 V. O TEA5767 e o OLED SSD1306 aceitam 5 V, entao este projeto
    nao precisa de regulador de 3.3 V nem de adaptacao de nivel no I2C.

    I2C (radio + display)  SDA = A4, SCL = A5
                           os pull-ups internos do Nano bastam; se quiser mais
                           margem, 4.7k de cada linha para o 5 V
    Antena de FM           antena que acompanha o modulo, no jack marcado ANT
    Audio                  cabo P2 do jack de saida do modulo para a caixa
    Antena de EMF          fio de 15 cm em A0, resistor de 3.3 M de A0 ao GND
    Antena capacitiva      resistor de 1 M entre D4 e D5, fio de 10 cm em D5
    DS18B20                dado em D6, resistor de 4.7k do dado ao 5 V
    PIR HC-SR501           opcional, saida em D7, alimentado com 5 V

  As tres antenas interferem entre si e no proprio Arduino. Separe-as o maximo
  que a caixa permitir. REM disparando sozinho quase sempre e layout.

  SOBRE O VOLUME
  O TEA5767 nao tem registrador de volume: a saida e de nivel fixo. Quem
  controla o volume e a caixa de som.
*/

#include <Wire.h>
#include <U8g2lib.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// Modo pagina: usa cerca de 128 bytes de RAM em vez dos 1024 do buffer cheio.
// No Nano, com as outras bibliotecas, o buffer cheio nao cabe com folga.
U8G2_SSD1306_128X64_NONAME_1_HW_I2C tela(U8G2_R0, U8X8_PIN_NONE);

#define TEA_ADDR 0x60

const uint8_t PIN_EMF     = A0;
const uint8_t PIN_REM_OUT = 4;
const uint8_t PIN_REM_IN  = 5;
const uint8_t PIN_DS18B20 = 6;
const uint8_t PIN_PIR     = 7;

OneWire barramento(PIN_DS18B20);
DallasTemperature termometro(&barramento);

// --- radio ------------------------------------------------------------------
// Frequencia em decimos de MHz: 875 = 87.5 MHz. O TEA5767 nao trabalha com
// numero de canal como o RDA5807M; recebe direto a palavra do PLL.

const uint16_t FREQ_MIN  = 875;   //  87.5 MHz
const uint16_t FREQ_MAX  = 1080;  // 108.0 MHz
const uint8_t  FREQ_STEP = 2;     // 200 kHz
const uint16_t DWELL_MS  = 120;   // tempo em cada canal

uint16_t freq = FREQ_MIN;

/*
  Palavra do PLL, injecao do lado alto (HLSI = 1):
      N = 4 * (fRF + 225 kHz) / 32768
  A conta e feita em Hz com uint32_t. 108.0 MHz da N = 13212, bem dentro dos
  14 bits disponiveis.
*/
uint16_t pllDe(uint16_t decimosMHz) {
  const uint32_t fHz = (uint32_t)decimosMHz * 100000UL;
  return (uint16_t)((4UL * (fHz + 225000UL)) / 32768UL);
}

/*
  Os cinco bytes de escrita do TEA5767:
    1  MUTE | SM | PLL[13:8]
    2  PLL[7:0]
    3  SUD | SSL1 SSL0 | HLSI | MS | MR | ML | SWP1
    4  SWP2 | STBY | BL | XTAL | SMUTE | HCC | SNC | SI
    5  PLLREF | DTC | 000000

  byte3 = 0x18 -> HLSI = 1 (injecao do lado alto) e MS = 1 (mono).
          Mono de proposito: em canal vazio o decodificador estereo so
          acrescenta chiado correlacionado entre os canais.
  byte4 = 0x10 -> XTAL = 1 (cristal de 32.768 kHz), e todo o resto em zero.
          SMUTE = 0 e o ponto mais importante do sketch inteiro: e o chiado
          do canal vazio que o aparelho precisa produzir. Com soft mute ligado
          o chip silencia justamente o que queremos ouvir.
          HCC = 0 e SNC = 0 pelo mesmo motivo: nada de filtrar o ruido.
*/
void sintoniza(uint16_t decimosMHz) {
  const uint16_t n = pllDe(decimosMHz);
  Wire.beginTransmission(TEA_ADDR);
  Wire.write((n >> 8) & 0x3F);   // MUTE = 0, SM = 0
  Wire.write(n & 0xFF);
  Wire.write(0x18);
  Wire.write(0x10);
  Wire.write(0x00);
  Wire.endTransmission();
}

// --- sensores ---------------------------------------------------------------

// Pico de 64 leituras. O fio de 15 cm funciona como antena para o campo de
// 60 Hz da rede; o resistor de 3.3 M e o que torna a entrada sensivel.
uint16_t leEmf() {
  uint16_t pico = 0;
  for (uint8_t i = 0; i < 64; i++) {
    const uint16_t v = analogRead(PIN_EMF);
    if (v > pico) pico = v;
  }
  return pico;
}

// Mede quantos ciclos a entrada leva para subir atraves do resistor de 1 M.
// Um corpo perto da antena aumenta a capacitancia e o tempo sobe. E isso, e
// so isso, que um REM pod faz.
uint16_t leRem() {
  uint32_t soma = 0;
  for (uint8_t amostra = 0; amostra < 4; amostra++) {
    pinMode(PIN_REM_IN, INPUT);
    digitalWrite(PIN_REM_OUT, LOW);
    delayMicroseconds(50);

    digitalWrite(PIN_REM_OUT, HIGH);
    uint16_t ciclos = 0;
    while (digitalRead(PIN_REM_IN) == LOW && ciclos < 3000) ciclos++;
    soma += ciclos;

    digitalWrite(PIN_REM_OUT, LOW);
    pinMode(PIN_REM_IN, OUTPUT);     // descarrega a antena
    digitalWrite(PIN_REM_IN, LOW);
    delayMicroseconds(50);
  }
  return soma / 4;
}

// --- linha de base ----------------------------------------------------------
// Numero cru de EMF e REM nao significa nada: depende do fio, da sala e da
// umidade. O que importa e o desvio em relacao ao ambiente. A base e medida no
// boot e depois acompanha a deriva lenta, mas so quando a leitura esta calma,
// para que um evento real nao seja absorvido pela propria base.

float baseEmf = 0, baseRem = 0;
bool  temTermometro = false;
bool  temPir = false;

float tempC   = 0;
uint16_t emf  = 0, rem = 0;
int16_t  dEmf = 0, dRem = 0;
bool     movimento = false;

void calibra() {
  uint32_t somaE = 0, somaR = 0;
  for (uint8_t i = 0; i < 16; i++) { somaE += leEmf(); somaR += leRem(); delay(20); }
  baseEmf = somaE / 16.0;
  baseRem = somaR / 16.0;
}

void atualizaBase() {
  if (abs(dEmf) < 6)  baseEmf = baseEmf * 0.99 + emf * 0.01;
  if (abs(dRem) < 10) baseRem = baseRem * 0.99 + rem * 0.01;
}

// --- display ----------------------------------------------------------------

void barra(uint8_t x, uint8_t y, int16_t valor, int16_t escala) {
  const uint8_t largura = 52;
  int16_t n = (int32_t)abs(valor) * largura / escala;
  if (n > largura) n = largura;
  tela.drawFrame(x, y, largura, 7);
  if (n > 0) tela.drawBox(x, y, n, 7);
}

void desenha() {
  tela.firstPage();
  do {
    tela.setFont(u8g2_font_profont17_tr);
    tela.setCursor(0, 14);
    tela.print(freq / 10); tela.print('.'); tela.print(freq % 10);
    tela.setFont(u8g2_font_5x7_tf);
    tela.drawStr(58, 13, "MHz");

    tela.drawHLine(0, 18, 128);

    tela.setFont(u8g2_font_5x7_tf);

    tela.drawStr(0, 29, "EMF");
    barra(22, 23, dEmf, 60);
    tela.setCursor(80, 29); tela.print(dEmf);

    tela.drawStr(0, 41, "REM");
    barra(22, 35, dRem, 120);
    tela.setCursor(80, 41); tela.print(dRem);

    if (temTermometro) {
      tela.setCursor(0, 53);
      tela.print(F("TEMP ")); tela.print(tempC, 1); tela.print(F(" C"));
    } else {
      tela.drawStr(0, 53, "TEMP --");
    }

    if (temPir) {
      tela.drawStr(0, 63, movimento ? "MOV  SIM" : "MOV  nao");
    }

    // mesmos limiares da versao RDA5807M: o dobro da banda morta da deriva.
    const bool presenca = (abs(dEmf) >= 12) || (abs(dRem) >= 20);
    const char *frase = presenca ? "há espírito" : "não há espírito";
    tela.drawUTF8(128 - tela.getUTF8Width(frase), 63, frase);
  } while (tela.nextPage());
}

// --- ciclo principal --------------------------------------------------------

uint32_t tRadio = 0, tSensor = 0, tTela = 0, tTemp = 0;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_REM_OUT, OUTPUT);
  pinMode(PIN_PIR, INPUT);

  // Barramento inteiro em 5 V: os pull-ups internos do AVR ficam ligados.
  Wire.begin();

  tela.begin();

  sintoniza(freq);

  termometro.begin();
  temTermometro = termometro.getDeviceCount() > 0;
  if (temTermometro) {
    termometro.setResolution(9);            // 9 bits converte em ~94 ms
    termometro.setWaitForConversion(false); // nao trava a varredura
    termometro.requestTemperatures();
  }

  // Se nada estiver ligado em D7 o pino flutua. Duas leituras iguais em HIGH
  // logo no boot, com o PIR ainda aquecendo, indicam que nao ha sensor.
  temPir = !(digitalRead(PIN_PIR) == HIGH && digitalRead(PIN_PIR) == HIGH);

  tela.firstPage();
  do {
    tela.setFont(u8g2_font_6x10_tr);
    tela.drawStr(0, 20, "calibrando...");
    tela.drawStr(0, 34, "fique longe da antena");
  } while (tela.nextPage());

  calibra();

  Serial.println(F("mhz,emf,d_emf,rem,d_rem,tempC,mov"));
}

void loop() {
  const uint32_t agora = millis();

  if (agora - tRadio >= DWELL_MS) {
    tRadio = agora;
    freq += FREQ_STEP;
    if (freq > FREQ_MAX) freq = FREQ_MIN;
    sintoniza(freq);
  }

  if (agora - tSensor >= 200) {
    tSensor = agora;

    emf = leEmf();
    rem = leRem();
    dEmf = (int16_t)(emf - baseEmf);
    dRem = (int16_t)(rem - baseRem);
    if (temPir) movimento = digitalRead(PIN_PIR) == HIGH;
    atualizaBase();

    Serial.print(freq / 10); Serial.print('.'); Serial.print(freq % 10);
    Serial.print(','); Serial.print(emf);
    Serial.print(','); Serial.print(dEmf);
    Serial.print(','); Serial.print(rem);
    Serial.print(','); Serial.print(dRem);
    Serial.print(',');
    if (temTermometro) Serial.print(tempC, 1);
    Serial.print(',');
    Serial.println(temPir ? (movimento ? 1 : 0) : -1);
  }

  if (temTermometro && agora - tTemp >= 1000) {
    tTemp = agora;
    tempC = termometro.getTempCByIndex(0);
    termometro.requestTemperatures();
  }

  if (agora - tTela >= 250) {
    tTela = agora;
    desenha();
  }
}
