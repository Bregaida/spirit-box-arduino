/*
  Spirit box basica - varredura continua de FM com RDA5807M
  -----------------------------------------------------------
  Arduino Nano + modulo RDA5807M com jack P2 + caixa de som ativa.

  Este e o sketch de primeira luz: roda com a Nano, o modulo de radio, a
  protoboard, os jumpers e o AMS1117. Nao precisa de display nem de sensor
  nenhum. E o que da para testar assim que essas pecas chegarem.

  Nenhuma biblioteca externa: so a Wire, que ja vem com a IDE.

  LIGACOES
    AMS1117 IN    -> 5V do Nano, GND -> GND, OUT -> trilha de 3.3 V
    RDA5807M VCC  -> 3.3 V
    RDA5807M GND  -> GND
    RDA5807M SDA  -> A4, com resistor de 4.7k de A4 para os 3.3 V
    RDA5807M SCL  -> A5, com resistor de 4.7k de A5 para os 3.3 V
    antena        -> o proprio cabo P2: a placa nao tem pino de antena
    cabo P2       -> jack do modulo para a caixa de som
    botao         -> D2 para o GND (opcional; sem ele o passo fica no padrao)

  ATENCAO: o RDA5807M e de 3.3 V. Ligar o VCC dele nos 5 V do Nano queima o
  modulo. Confira a serigrafia do AMS1117 duas vezes antes de energizar: IN e
  OUT trocados mandam 5 V para o radio.

  O QUE ELE FAZ
  Varre de 87.0 a 108.0 MHz em passos de 200 kHz, parando o tempo definido em
  cada frequencia, e volta ao inicio. O audio nunca e silenciado: o chiado
  entre emissoras e o ponto do aparelho. Cada aperto no botao troca o tempo de
  parada entre 120, 250, 400 e 60 ms.

  O SOFTMUTE do chip fica desligado de proposito, no registrador 0x04. Ligado,
  ele silenciaria exatamente os canais vazios que produzem o chiado.

  NAO HA NADA DE SOBRENATURAL AQUI. O aparelho pula de emissora em emissora
  rapido demais para o cerebro acompanhar, e o cerebro preenche as lacunas com
  palavras que nao foram ditas. Isso se chama pareidolia auditiva, e e o unico
  fenomeno que este circuito realmente demonstra.
*/

#include <Wire.h>

#define RDA_SEQ_ADDR 0x10

const uint8_t PIN_BOTAO = 2;

// Grade brasileira: emissoras nos decimos impares, 87.9 a 107.9.
// CHAN = (MHz - 87.0) * 10. Ver a explicacao longa em spirit-box-b.ino.
const uint16_t CHAN_MIN  = 9;    //  87.9 MHz
const uint16_t CHAN_MAX  = 209;  // 107.9 MHz
const uint8_t  CHAN_STEP = 2;    // 200 kHz

const uint8_t VOLUME = 15;       // 0 a 15

const uint16_t DWELLS[] = { 120, 250, 400, 60 };
uint8_t  iDwell = 0;
uint16_t canal  = CHAN_MIN;
uint32_t tRadio = 0;

void rdaWrite(uint16_t r02, uint16_t r03, uint16_t r04, uint16_t r05) {
  Wire.beginTransmission(RDA_SEQ_ADDR);
  Wire.write(r02 >> 8); Wire.write(r02 & 0xFF);
  Wire.write(r03 >> 8); Wire.write(r03 & 0xFF);
  Wire.write(r04 >> 8); Wire.write(r04 & 0xFF);
  Wire.write(r05 >> 8); Wire.write(r05 & 0xFF);
  Wire.endTransmission();
}

void sintoniza(uint16_t c) {
  // 0xC005 = saida ativa, sem mute, NEW_METHOD, ENABLE.
  // r04 = 0x0000 deixa o SOFTMUTE desligado.
  rdaWrite(0xC005, (c << 6) | 0x0010, 0x0000, 0x88C0 | (VOLUME & 0x0F));
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOTAO, INPUT_PULLUP);

  Wire.begin();
  // Desliga os pull-ups internos de 5 V: o barramento e de 3.3 V.
  digitalWrite(SDA, LOW);
  digitalWrite(SCL, LOW);

  Wire.beginTransmission(RDA_SEQ_ADDR);     // soft reset
  Wire.write(0x00); Wire.write(0x02);
  Wire.endTransmission();
  delay(50);
  sintoniza(canal);

  Serial.println(F("Spirit box basica - RDA5807M"));
  Serial.println(F("87.0 a 108.0 MHz, passo 200 kHz"));
  Serial.print(F("parada: ")); Serial.print(DWELLS[iDwell]); Serial.println(F(" ms"));
}

void loop() {
  const uint32_t agora = millis();

  if (agora - tRadio >= DWELLS[iDwell]) {
    tRadio = agora;
    canal += CHAN_STEP;
    if (canal > CHAN_MAX) canal = CHAN_MIN;
    sintoniza(canal);

    const uint16_t decimos = 870 + canal;
    Serial.print(decimos / 10); Serial.print('.'); Serial.println(decimos % 10);
  }

  if (digitalRead(PIN_BOTAO) == LOW) {
    delay(50);                                   // debounce
    if (digitalRead(PIN_BOTAO) == LOW) {
      while (digitalRead(PIN_BOTAO) == LOW) delay(10);
      iDwell = (iDwell + 1) % (sizeof(DWELLS) / sizeof(DWELLS[0]));
      Serial.print(F("parada: ")); Serial.print(DWELLS[iDwell]);
      Serial.println(F(" ms"));
    }
  }
}
