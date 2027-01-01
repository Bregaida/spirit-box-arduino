/*
  Bisseccao do cartao - acha o que no firmware derruba o microSD
  ---------------------------------------------------------------------
  O cartao-so.ino inicializa o cartao sem erro, inclusive com o monitor
  serial aberto, ou seja, depois de um reinicio por DTR. O firmware da
  spirit box falha no mesmo cartao, nos mesmos fios, no mesmo instante.
  Logo, nao e o cartao, nem a fiacao, nem o reinicio em si: e alguma
  coisa que o firmware faz e o teste nao faz.

  Este sketch tenta inicializar o cartao cinco vezes, acrescentando antes
  de cada tentativa mais um pedaco do que o firmware faz. A primeira
  etapa que falhar aponta o culpado, numa gravacao so.

    etapa 0  cartao sozinho, como no cartao-so.ino
    etapa 1  + os pinos que o firmware configura antes do cartao
    etapa 2  + o barramento I2C aberto
    etapa 3  + o display inicializado, com a bomba de carga ligada
    etapa 4  + o radio ligado e sintonizado

  Entre uma etapa e outra o cartao e desmontado com end(), entao cada
  tentativa comeca limpa.

  Monitor serial em 115200. Roda uma vez e para.
*/

#include <SPI.h>
#include <SdFat.h>
#include <Wire.h>
#include <U8x8lib.h>
#include <OneWire.h>
#include <DallasTemperature.h>

const uint8_t PIN_CS      = 10;
const uint8_t PIN_REM_OUT = 4;
const uint8_t PIN_PIR     = 7;
const uint8_t PIN_PIR2    = 8;
const uint8_t PIN_DS18B20 = 6;
const uint8_t PINO_BARRA[5] = { A1, A2, A3, 2, 3 };

#define RDA_SEQ_ADDR ((uint8_t)0x10)

SdFat32 cartao;
U8X8_SSD1306_128X64_NONAME_HW_I2C tela(U8X8_PIN_NONE);
OneWire barramento(PIN_DS18B20);
DallasTemperature termometro(&barramento);

void destrava() {
  pinMode(PIN_CS, OUTPUT); digitalWrite(PIN_CS, HIGH);
  pinMode(11, OUTPUT);     digitalWrite(11, HIGH);
  pinMode(13, OUTPUT);
  for (uint8_t i = 0; i < 100; i++) {
    digitalWrite(13, HIGH); delayMicroseconds(5);
    digitalWrite(13, LOW);  delayMicroseconds(5);
  }
}

// Devolve true se inicializou. Imprime o erro com nome quando falha.
bool tenta(uint8_t etapa, const __FlashStringHelper *oque) {
  Serial.print(F("\netapa "));
  Serial.print(etapa);
  Serial.print(F(" - "));
  Serial.println(oque);

  cartao.end();
  delay(50);
  destrava();

  if (cartao.begin(PIN_CS, SD_SCK_MHZ(4))) {
    Serial.println(F("  cartao OK"));
    return true;
  }
  Serial.print(F("  FALHOU: "));
  cartao.initErrorPrint(&Serial);
  return false;
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println(F("=== BISSECCAO DO CARTAO ==="));
  Serial.print(F("RAM livre no inicio: "));
  {
    extern int __heap_start, *__brkval;
    int v;
    Serial.println((int)&v - (__brkval == 0 ? (int)&__heap_start : (int)__brkval));
  }

  if (!tenta(0, F("cartao sozinho"))) { fim(); return; }

  // Etapa 1: os pinos que o firmware mexe antes de falar com o cartao.
  pinMode(PIN_REM_OUT, OUTPUT);
  pinMode(PIN_PIR,  INPUT);
  pinMode(PIN_PIR2, INPUT);
  for (uint8_t i = 0; i < 5; i++) {
    pinMode(PINO_BARRA[i], OUTPUT);
    digitalWrite(PINO_BARRA[i], LOW);
  }
  if (!tenta(1, F("+ pinos do firmware"))) { fim(); return; }

  // Etapa 2: o barramento I2C aberto, com os pull-ups internos desligados.
  Wire.begin();
  Wire.setWireTimeout(25000, true);
  Wire.clearWireTimeoutFlag();
  digitalWrite(SDA, LOW);
  digitalWrite(SCL, LOW);
  if (!tenta(2, F("+ I2C aberto"))) { fim(); return; }

  // Etapa 3: o display ligado. A bomba de carga dele sobe para uns 7,5 V
  // e e a fonte de ruido mais obvia da placa.
  tela.begin();
  tela.setFont(u8x8_font_chroma48medium8_r);
  tela.drawString(0, 0, "bisseccao");
  if (!tenta(3, F("+ display ligado"))) { fim(); return; }

  // Etapa 4: o radio ligado e sintonizado, puxando corrente dos 3,3 V.
  Wire.beginTransmission(RDA_SEQ_ADDR);
  Wire.write(0x00); Wire.write(0x02);
  Wire.endTransmission();
  delay(50);
  Wire.beginTransmission(RDA_SEQ_ADDR);
  Wire.write(0xC0); Wire.write(0x05);
  Wire.write(0x02); Wire.write(0x50);   // canal 9 = 87,9 MHz, TUNE
  Wire.write(0x00); Wire.write(0x00);
  Wire.write(0x88); Wire.write(0xCF);
  Wire.endTransmission();
  delay(100);
  if (!tenta(4, F("+ radio ligado"))) { fim(); return; }

  // Etapa 5: o termometro, que e a ultima coisa antes da calibracao.
  termometro.begin();
  Serial.print(F("\nDS18B20 encontrados: "));
  Serial.println(termometro.getDeviceCount());
  if (!tenta(5, F("+ DS18B20"))) { fim(); return; }

  Serial.println(F("\nPassou em todas as etapas."));
  Serial.println(F("Entao nao e nada do que o firmware faz antes do cartao."));
  fim();
}

void fim() {
  Serial.print(F("\nRAM livre no fim: "));
  extern int __heap_start, *__brkval;
  int v;
  Serial.println((int)&v - (__brkval == 0 ? (int)&__heap_start : (int)__brkval));
  Serial.println(F("=== fim ==="));
}

void loop() {}
