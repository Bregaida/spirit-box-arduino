/*
  Spirit box basica - varredura continua de FM com TEA5767
  ----------------------------------------------------------
  Arduino Nano + modulo TEA5767 + caixa de som ativa no jack P2.

  Este e o sketch de primeira luz: roda com a Nano, o modulo de radio, a
  protoboard e os jumpers. Nao precisa de display, nem de sensor, nem de
  resistor nenhum. E o que da para testar assim que essas quatro pecas
  chegarem, enquanto o resto ainda vem a caminho.

  Nenhuma biblioteca externa: so a Wire, que ja vem com a IDE.

  LIGACOES
    TEA5767 VCC   -> 5V do Nano
    TEA5767 GND   -> GND
    TEA5767 SDA   -> A4
    TEA5767 SCL   -> A5
    antena        -> jack ANT do modulo (a que acompanha o modulo)
    cabo P2       -> jack de saida do modulo para a caixa de som
    botao         -> D2 para o GND (opcional; sem ele o passo fica no padrao)

  Os pull-ups internos do Nano bastam para o I2C nesta montagem.

  O QUE ELE FAZ
  Varre de 87.5 a 108.0 MHz em passos de 200 kHz, parando o tempo definido em
  cada frequencia, e volta ao inicio. O audio nunca e silenciado: o chiado
  entre emissoras e o ponto do aparelho. Cada aperto no botao troca o tempo de
  parada entre 60, 120, 250 e 400 ms.

  O soft mute do chip fica desligado de proposito. Ligado, ele silenciaria
  exatamente os canais vazios que produzem o chiado.

  NAO HA NADA DE SOBRENATURAL AQUI. O aparelho pula de emissora em emissora
  rapido demais para o cerebro acompanhar, e o cerebro preenche as lacunas com
  palavras que nao foram ditas. Isso se chama pareidolia auditiva, e e o unico
  fenomeno que este circuito realmente demonstra.
*/

#include <Wire.h>

#define TEA_ADDR 0x60

const uint8_t PIN_BOTAO = 2;

const uint16_t FREQ_MIN  = 875;   //  87.5 MHz
const uint16_t FREQ_MAX  = 1080;  // 108.0 MHz
const uint8_t  FREQ_STEP = 2;     // 200 kHz

const uint16_t DWELLS[] = { 120, 250, 400, 60 };
uint8_t  iDwell = 0;
uint16_t freq   = FREQ_MIN;
uint32_t tRadio = 0;

// Palavra do PLL para injecao do lado alto: N = 4 * (fRF + 225 kHz) / 32768.
uint16_t pllDe(uint16_t decimosMHz) {
  const uint32_t fHz = (uint32_t)decimosMHz * 100000UL;
  return (uint16_t)((4UL * (fHz + 225000UL)) / 32768UL);
}

/*
  Cinco bytes de escrita:
    1  MUTE | SM | PLL[13:8]        MUTE = 0, o audio passa
    2  PLL[7:0]
    3  0x18 = HLSI (lado alto) + MS (mono)
    4  0x10 = XTAL de 32.768 kHz; SMUTE, HCC e SNC em zero
    5  0x00
*/
void sintoniza(uint16_t decimosMHz) {
  const uint16_t n = pllDe(decimosMHz);
  Wire.beginTransmission(TEA_ADDR);
  Wire.write((n >> 8) & 0x3F);
  Wire.write(n & 0xFF);
  Wire.write(0x18);
  Wire.write(0x10);
  Wire.write(0x00);
  Wire.endTransmission();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOTAO, INPUT_PULLUP);

  Wire.begin();
  delay(100);
  sintoniza(freq);

  Serial.println(F("Spirit box basica - TEA5767"));
  Serial.println(F("87.5 a 108.0 MHz, passo 200 kHz"));
  Serial.print(F("parada: ")); Serial.print(DWELLS[iDwell]); Serial.println(F(" ms"));
}

void loop() {
  const uint32_t agora = millis();

  if (agora - tRadio >= DWELLS[iDwell]) {
    tRadio = agora;
    freq += FREQ_STEP;
    if (freq > FREQ_MAX) freq = FREQ_MIN;
    sintoniza(freq);

    Serial.print(freq / 10); Serial.print('.'); Serial.println(freq % 10);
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
