/*
  Radio parado numa estacao - teste do cabo P2 e do conector
  ---------------------------------------------------------------------
  Este sketch nao usa o display, nem o cartao, nem os sensores. Ele acha
  a estacao mais forte, para nela e fica la, imprimindo a forca do sinal
  duas vezes por segundo, para sempre.

  PARA QUE SERVE
  No RDA5807M o cabo P2 e a antena: o mesmo contato leva o audio para a
  caixa de som e traz o sinal de radio para o chip. Por isso um conector
  com mau contato da os dois sintomas ao mesmo tempo, som fraco e
  recepcao ruim, e e dificil separar um do outro de ouvido.

  Com o numero na tela a separacao fica facil. Com o radio parado numa
  estacao, mexa no cabo: gire o plugue, empurre, puxe de leve, balance o
  fio perto do conector.

    numero firme e som firme ............. conector bom
    numero pula quando voce mexe ......... mau contato no conector
    numero firme e som que falha ......... o problema e do cabo de audio
                                           ou da caixa, nao do radio
    numero sempre baixo, som so chiado ... antena ruim: pode ser o plugue
                                           mal encaixado, ou falta de solda

  O numero e o RSSI, de 0 a 127. Uma emissora de verdade costuma passar
  de 20. Canal vazio fica abaixo de 12.

  Hardware: so o radio. SDA = A4, SCL = A5, VCC = 3,3 V, GND, os dois
  resistores de 4,7 k, e o cabo P2 ligado no jack e na caixa de som.
*/

#include <Wire.h>

#define RDA_SEQ_ADDR ((uint8_t)0x10)
#define RDA_IDX_ADDR ((uint8_t)0x11)

const uint8_t  VOLUME    = 15;   // 0 a 15, no maximo de proposito
const uint16_t CHAN_MIN  = 9;    //  87,9 MHz
const uint16_t CHAN_MAX  = 209;  // 107,9 MHz
const uint8_t  CHAN_STEP = 2;    // 200 kHz, o passo do plano brasileiro

// Canal fixo, para quando voce quiser escolher a estacao na mao. Deixe em
// zero para o sketch procurar sozinho a mais forte. Para fixar, use
// CANAL = (MHz - 87,0) * 10: 96,1 MHz vira 91, e 101,1 MHz vira 141.
const uint16_t CANAL = 93;    // 96,3 MHz, a mais forte medida hoje

bool radioOk = false;

uint8_t rdaWrite(uint16_t r02, uint16_t r03, uint16_t r04, uint16_t r05) {
  Wire.beginTransmission(RDA_SEQ_ADDR);
  Wire.write(r02 >> 8); Wire.write(r02 & 0xFF);
  Wire.write(r03 >> 8); Wire.write(r03 & 0xFF);
  Wire.write(r04 >> 8); Wire.write(r04 & 0xFF);
  Wire.write(r05 >> 8); Wire.write(r05 & 0xFF);
  return Wire.endTransmission();
}

// Le os registradores 0x0A e 0x0B, que e o que a leitura sequencial do
// chip entrega. Confere a quantidade de bytes antes de montar os valores:
// sem isso, com o buffer vazio, Wire.read() devolve -1 e os dois viram
// 0xFFFF, que o resto do codigo leria como sinal maximo.
bool rdaRead(uint16_t &r0A, uint16_t &r0B) {
  if (Wire.requestFrom(RDA_SEQ_ADDR, (uint8_t)4) != (uint8_t)4) return false;
  r0A  = ((uint16_t)(uint8_t)Wire.read()) << 8; r0A |= (uint8_t)Wire.read();
  r0B  = ((uint16_t)(uint8_t)Wire.read()) << 8; r0B |= (uint8_t)Wire.read();
  return true;
}

// O registrador 0x00 guarda a identificacao do chip, que deve ser 0x5804
// ou 0x5808. Serve para distinguir "o radio respondeu" de "alguem
// respondeu nesse endereco".
bool leId(uint16_t &id) {
  Wire.beginTransmission(RDA_IDX_ADDR);
  Wire.write((uint8_t)0x00);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(RDA_IDX_ADDR, (uint8_t)2) != (uint8_t)2) return false;
  id  = ((uint16_t)(uint8_t)Wire.read()) << 8;
  id |= (uint8_t)Wire.read();
  return true;
}

void sintoniza(uint16_t c) {
  // 0xC005: DHIZ liga a saida de audio, DMUTE tira o mute, NEW_METHOD
  //         melhora a sensibilidade, ENABLE liga o chip. CLK_MODE fica
  //         em 000, que e o cristal de 32,768 kHz do modulo.
  // r03   : canal nos bits 15:6 e TUNE no bit 4. BAND 00 e a faixa de
  //         87 a 108 MHz e SPACE 00 e o passo de 100 kHz.
  // r04   : zero deixa o softmute desligado de proposito. Queremos ouvir
  //         o chiado do canal vazio, porque e ele que prova que o
  //         receptor esta vivo.
  // r05   : 0x88C0 poe LNA_PORT_SEL em 11, que e o que faz a entrada de
  //         radio usar a linha de audio como antena.
  radioOk = (rdaWrite(0xC005, (c << 6) | 0x0010,
                      0x0000, 0x88C0 | (VOLUME & 0x0F)) == 0);
}

// Espera o bit STC, que e o aviso do chip de que terminou de sintonizar.
// Numero lido no meio da troca de canal nao vale nada. Desiste depois de
// 300 ms para nao travar o programa se o radio sumir do barramento.
bool esperaSintonia() {
  const uint32_t limite = millis() + 300;
  uint16_t a, b;
  while (millis() < limite) {
    if (rdaRead(a, b) && (a & 0x4000)) return true;
    delay(5);
  }
  return false;
}

void imprimeCanal(uint16_t c, uint8_t rssi, bool fm, bool estereo) {
  const uint16_t decimos = 870 + c;
  if (decimos < 1000) Serial.print(' ');
  Serial.print(decimos / 10); Serial.print('.'); Serial.print(decimos % 10);
  Serial.print(F(" MHz  "));

  if (rssi < 10) Serial.print(' ');
  if (rssi < 100) Serial.print(' ');
  Serial.print(rssi);
  Serial.print(' ');
  // Uma barra de ate 40 tracos, um a cada 3 contagens de RSSI.
  for (uint8_t i = 0; i < rssi / 3 && i < 40; i++) Serial.print('#');

  if (fm)      Serial.print(F("  <= EMISSORA"));
  if (estereo) Serial.print(F(" estereo"));
  Serial.println();
}


void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println(F("=== RADIO PARADO NUMA ESTACAO ==="));
  Serial.println(F("# mexa no cabo P2 e veja se o numero pula"));

  Wire.begin();
  Wire.setClock(50000);
  Wire.setWireTimeout(25000, true);

  // Soft reset do chip antes de qualquer coisa, para ele nao herdar
  // configuracao de um programa anterior.
  Serial.print(F("# soft reset: "));
  Serial.println(rdaWrite(0x0002, 0x0000, 0x0000, 0x0000) == 0
                 ? F("ok") : F("FALHOU"));
  delay(50);

  uint16_t id;
  Serial.print(F("# ID do chip: "));
  if (leId(id)) { Serial.print(F("0x")); Serial.println(id, HEX); }
  else          Serial.println(F("nao respondeu"));
  delay(50);

  uint16_t alvo = CANAL;

  if (alvo == 0) {
    // Varredura rapida, so para achar a mais forte. 120 ms por canal ja
    // basta porque aqui nao interessa ouvir, so medir.
    Serial.println(F("# procurando a estacao mais forte..."));
    uint8_t melhorRssi = 0;
    for (uint16_t c = CHAN_MIN; c <= CHAN_MAX; c += CHAN_STEP) {
      sintoniza(c);
      esperaSintonia();
      delay(120);
      uint16_t a, b;
      if (!rdaRead(a, b)) continue;
      const uint8_t rssi = (uint8_t)(b >> 9);
      if (rssi > melhorRssi) { melhorRssi = rssi; alvo = c; }
    }
    Serial.print(F("# mais forte: RSSI "));
    Serial.println(melhorRssi);
  }

  if (alvo == 0) alvo = 91;   // 96,1 MHz, caso a varredura nao ache nada

  sintoniza(alvo);
  esperaSintonia();

  const uint16_t decimos = 870 + alvo;
  Serial.print(F("# parado em "));
  Serial.print(decimos / 10); Serial.print('.'); Serial.println(decimos % 10);
  Serial.println(F("# agora mexa no cabo"));
  Serial.println();
}

void loop() {
  uint16_t a, b;
  if (!rdaRead(a, b)) {
    Serial.println(F("radio nao respondeu"));
    delay(500);
    return;
  }

  const uint8_t rssi    = (uint8_t)(b >> 9);
  const bool    fm      = (b & 0x0100) != 0;
  const bool    estereo = (a & 0x0400) != 0;

  if (rssi < 10)  Serial.print(' ');
  if (rssi < 100) Serial.print(' ');
  Serial.print(rssi);
  Serial.print(' ');
  for (uint8_t i = 0; i < rssi / 3 && i < 40; i++) Serial.print('#');
  if (fm)      Serial.print(F("  emissora"));
  if (estereo) Serial.print(F(" estereo"));
  Serial.println();

  delay(500);
}
