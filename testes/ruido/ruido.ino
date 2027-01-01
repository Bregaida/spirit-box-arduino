/*
  Medidor de ruido - de onde vem o barulho que surda o radio
  ---------------------------------------------------------------------
  Este sketch para num canal VAZIO e fica medindo. Num canal sem emissora
  o RSSI nao mede sinal: mede o ruido que o proprio aparelho produz.

  O NUMERO QUE IMPORTA
  De manha, com o radio sozinho na bancada, o piso de ruido era 8 a 12.
  Com a spirit box montada dentro da caixa, subiu para 35 a 40. Essa
  diferenca de tres vezes e o que esta surdando o receptor: emissora
  fraca fica enterrada embaixo dela, e o audio sai baixo porque em FM
  sinal fraco entrega nivel menor.

  COMO USAR
  Deixe rodando e va tirando UMA COISA DE CADA VEZ, esperando cinco
  segundos entre uma e outra para o numero assentar:

    1. o VDD do display (o fio de alimentacao dele, so esse)
    2. o VCC do modulo do cartao
    3. a antena do EMF, o fio de 15 cm da coluna 50
    4. a antena do REM, o fio de 10 cm da coluna 61
    5. por fim, estique o cabo P2 para longe de tudo

  Anote o numero depois de cada passo. O que fizer o numero cair e a
  fonte do ruido. Se nada fizer diferenca, o barulho vem do proprio Nano
  e a solucao e distancia: o radio e a antena longe da eletronica.

  Canal 93 = 96,3 MHz, que as medidas de hoje mostraram ser vazio:
  RSSI alto, nenhuma marca de emissora, e so chiado no alto-falante.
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
const uint16_t CANAL = 0;     // 0 = procurar o canal mais silencioso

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
  Serial.println(F("=== MEDIDOR DE RUIDO ==="));
  Serial.println(F("# tire uma peca de cada vez e veja o numero cair"));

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
    // Procura o canal MAIS SILENCIOSO da banda, e nao o mais forte.
    // Um canal escolhido na mao pode ter emissora sem a gente saber: foi
    // o que aconteceu com 96,3, que eu tratei como vazio e depois apareceu
    // marcado como emissora. O chip decide melhor do que eu.
    //
    // A parada e de 250 ms, maior que os 120 ms da varredura comum, para
    // o indicador de sinal assentar. Numero lido cedo demais sai baixo e
    // faria um canal ocupado parecer silencioso.
    Serial.println(F("# procurando o canal mais silencioso..."));
    uint8_t menorRssi = 255;
    for (uint16_t c = CHAN_MIN; c <= CHAN_MAX; c += CHAN_STEP) {
      sintoniza(c);
      esperaSintonia();
      delay(250);
      uint16_t a, b;
      if (!rdaRead(a, b)) continue;
      const uint8_t rssi = (uint8_t)(b >> 9);
      const bool    fm   = (b & 0x0100) != 0;
      if (fm) continue;                      // tem emissora, nao serve
      if (rssi < menorRssi) { menorRssi = rssi; alvo = c; }
    }
    Serial.print(F("# mais silencioso: RSSI "));
    Serial.println(menorRssi);
  }

  if (alvo == 0) alvo = 93;   // 96,3 MHz, caso a varredura nao ache nada

  sintoniza(alvo);
  esperaSintonia();

  const uint16_t decimos = 870 + alvo;
  Serial.print(F("# parado em "));
  Serial.print(decimos / 10); Serial.print('.'); Serial.println(decimos % 10);
  Serial.println(F("# canal vazio: este numero e o ruido do aparelho"));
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
