/*
  Analisador de ocupacao de FM com TEA5767
  ------------------------------------------
  Mesma montagem da spirit box. A caixa de som pode ficar ligada ou nao: o
  sketch mantem o audio em mute, porque aqui o que interessa e a medida, nao
  o som.

  O que ele faz: varre 87.5 - 108.0 MHz de 100 em 100 kHz, e em cada canal le
  tres coisas do chip:
    LEV      - forca do sinal, escala de 0 a 15 do proprio TEA5767
    IF_OK    - o contador de frequencia intermediaria caiu na janela correta,
               o que indica portadora de verdade e nao so ruido forte
    STEREO   - o piloto de estereo foi detectado no canal

  A saida sai em CSV no monitor serial (115200), pronta para colar em planilha,
  mais um grafico de barras em texto e um resumo no fim de cada varredura.

  USO PARA O TESTE DE BLINDAGEM
  Aperte o botao em D2 para rodar uma varredura nova. Rode uma fora da
  blindagem, outra dentro, e compare os resumos: numero de emissoras
  detectadas, LEV medio e LEV maximo. A queda e a atenuacao da blindagem.

  SOBRE A ESCALA
  O LEV do TEA5767 tem 4 bits, ou seja 16 degraus, contra os 128 do RDA5807M.
  E uma escala relativa, nao e dBm calibrado. Serve bem para comparar canais
  entre si e para comparar a mesma faixa antes e depois de uma blindagem, mas
  a resolucao e grossa: diferencas pequenas de sinal nao aparecem. Para o teste
  da gaiola de Faraday isso basta, porque a queda esperada e grande.

  SOBRE O IF_OK
  Depois de sintonizar, o chip conta a frequencia intermediaria. Se a
  portadora estiver centrada, a contagem fica perto de 0x36 (54 decimal).
  Ruido de banda larga nao produz esse valor. E o substituto mais proximo do
  bit FM_TRUE que o RDA5807M oferecia.
*/

#include <Wire.h>

#define TEA_ADDR 0x60

const uint8_t PIN_START = 2;    // botao para terra - dispara nova varredura
const uint8_t PIN_LED   = 13;

const uint16_t FREQ_MIN  = 875;   //  87.5 MHz
const uint16_t FREQ_MAX  = 1080;  // 108.0 MHz
const uint8_t  FREQ_STEP = 1;     // 100 kHz

// Acima deste LEV o canal entra no resumo como ocupado, mesmo sem IF_OK.
const uint8_t LEV_PISO = 5;

// Janela aceita do contador de IF. O valor ideal e 0x36.
const uint8_t IF_MIN = 0x31;
const uint8_t IF_MAX = 0x3B;

uint16_t varredura = 0;

uint16_t pllDe(uint16_t decimosMHz) {
  const uint32_t fHz = (uint32_t)decimosMHz * 100000UL;
  return (uint16_t)((4UL * (fHz + 225000UL)) / 32768UL);
}

// Escreve os cinco bytes. MUTE = 1 o tempo todo: aqui so se mede.
// byte3 = 0x18 -> HLSI (lado alto) e MS (mono).
// byte4 = 0x10 -> XTAL de 32.768 kHz; SMUTE, HCC e SNC desligados para que o
//                 nivel lido seja o do sinal cru, sem filtro nenhum.
void teaWrite(uint16_t n) {
  Wire.beginTransmission(TEA_ADDR);
  Wire.write(0x80 | ((n >> 8) & 0x3F));   // MUTE = 1
  Wire.write(n & 0xFF);
  Wire.write(0x18);
  Wire.write(0x10);
  Wire.write(0x00);
  Wire.endTransmission();
}

// Le os cinco bytes de status.
//   b0  RF (pronto) | BLF | PLL[13:8]
//   b1  PLL[7:0]
//   b2  STEREO | IF[6:0]
//   b3  LEV[3:0] | CI[2:0] | 0
//   b4  reservado
bool teaRead(uint8_t *b) {
  if (Wire.requestFrom(TEA_ADDR, (uint8_t)5) != 5) return false;
  for (uint8_t i = 0; i < 5; i++) b[i] = Wire.read();
  return true;
}

// Sintoniza e espera o chip levantar o bit de pronto.
bool sintoniza(uint16_t decimosMHz) {
  teaWrite(pllDe(decimosMHz));

  const uint32_t limite = millis() + 120;
  uint8_t b[5];
  while (millis() < limite) {
    if (teaRead(b) && (b[0] & 0x80)) return true;
    delay(2);
  }
  return false;
}

void barra(uint8_t lev) {
  const uint8_t n = lev * 2;                // 0..30 colunas
  for (uint8_t i = 0; i < n; i++) Serial.write('#');
}

void imprimeFreq(uint16_t decimosMHz) {
  Serial.print(decimosMHz / 10); Serial.write('.'); Serial.print(decimosMHz % 10);
}

void varre() {
  varredura++;

  Serial.println();
  Serial.print(F("=== varredura ")); Serial.print(varredura);
  Serial.println(F(" ==="));
  Serial.println(F("mhz,lev,if_ok,estereo"));

  uint16_t emissoras = 0;
  uint16_t ocupados  = 0;
  uint32_t soma      = 0;
  uint16_t contagem  = 0;
  uint8_t  levMax    = 0;
  uint16_t freqMax   = FREQ_MIN;

  for (uint16_t f = FREQ_MIN; f <= FREQ_MAX; f += FREQ_STEP) {
    digitalWrite(PIN_LED, HIGH);

    if (!sintoniza(f)) {
      imprimeFreq(f);
      Serial.println(F(",,timeout,"));
      digitalWrite(PIN_LED, LOW);
      continue;
    }
    delay(12);                               // deixa o nivel assentar

    uint8_t b[5];
    if (!teaRead(b)) {
      imprimeFreq(f);
      Serial.println(F(",,erro,"));
      digitalWrite(PIN_LED, LOW);
      continue;
    }

    const uint8_t lev     = (b[3] >> 4) & 0x0F;
    const uint8_t contIf  = b[2] & 0x7F;
    const bool    ifOk    = (contIf >= IF_MIN && contIf <= IF_MAX);
    const bool    estereo = b[2] & 0x80;

    imprimeFreq(f);
    Serial.print(',');  Serial.print(lev);
    Serial.print(',');  Serial.print(ifOk    ? 1 : 0);
    Serial.print(',');  Serial.print(estereo ? 1 : 0);
    Serial.print(F("  "));
    barra(lev);
    Serial.println();

    if (ifOk) emissoras++;
    if (lev >= LEV_PISO) ocupados++;
    if (lev > levMax) { levMax = lev; freqMax = f; }
    soma += lev;
    contagem++;

    digitalWrite(PIN_LED, LOW);
  }

  Serial.println(F("--- resumo ---"));
  Serial.print(F("emissoras (IF_OK): ")); Serial.println(emissoras);
  Serial.print(F("canais acima do piso ")); Serial.print(LEV_PISO);
  Serial.print(F(": ")); Serial.println(ocupados);
  Serial.print(F("lev medio x10: "));
  Serial.println(contagem ? (soma * 10 / contagem) : 0);
  Serial.print(F("lev maximo: ")); Serial.print(levMax);
  Serial.print(F(" em ")); imprimeFreq(freqMax); Serial.println(F(" MHz"));
  Serial.println(F("aperte o botao em D2 para repetir"));
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_START, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);

  // Barramento inteiro em 5 V: os pull-ups internos do AVR ficam ligados.
  Wire.begin();
  delay(100);

  Serial.println(F("Analisador de ocupacao de FM. 87.5 - 108.0 MHz, passo 100 kHz."));
  varre();
}

void loop() {
  if (digitalRead(PIN_START) == LOW) {
    delay(50);                               // debounce
    if (digitalRead(PIN_START) == LOW) {
      while (digitalRead(PIN_START) == LOW) delay(10);
      varre();
    }
  }
}
