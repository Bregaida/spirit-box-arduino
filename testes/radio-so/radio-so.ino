/*
  Teste do radio sozinho - RDA5807M com audio ligado
  ---------------------------------------------------------------------
  Este sketch nao usa o display, nem o cartao, nem os sensores. Ele so
  conversa com o radio. Serve para responder uma pergunta de cada vez:
  o receptor funciona, e o audio sai pelo jack P2?

  Hardware necessario, nada alem disso:
    RDA5807M  SDA = A4, SCL = A5, VCC = 3,3 V, GND
    dois resistores de 4,7 k puxando SDA e SCL para os 3,3 V
    cabo P2 ligado no jack do radio e na caixa de som
  O resto pode ficar espetado na protoboard, este programa ignora tudo.

  O cabo P2 e a antena. Sem ele plugado o radio nao recebe nada, e o
  sketch vai medir so o ruido do proprio Arduino.

  A GRADE DE CANAIS DO BRASIL
  Este e o ponto que muda em relacao ao firmware da spirit box. No Brasil
  as emissoras de FM ficam nos decimos impares: 87.9, 88.1, 88.3, e assim
  por diante ate 107.9. O firmware comecava a varredura em 87.0 e andava
  de 200 em 200 kHz, o que da 87.0, 87.2, 87.4 - decimos pares, sempre
  exatamente no meio do caminho entre duas emissoras. Por isso ele nunca
  via estacao nenhuma. Aqui a varredura comeca em 87.9.

  O QUE ELE FAZ
  Varre a banda de 87,9 a 107,9 MHz parando 2 segundos em cada canal, com
  o audio aberto, imprimindo a forca do sinal no monitor serial a 115200.
  No fim da passagem ele volta para o canal mais forte que encontrou e
  fica 30 segundos parado nele, para voce ouvir com calma. Depois recomeca.
*/

#include <Wire.h>

#define RDA_SEQ_ADDR ((uint8_t)0x10)  // escrita a partir de 0x02, leitura de 0x0A
#define RDA_IDX_ADDR ((uint8_t)0x11)  // acesso indexado, usado so para o ID

const uint8_t  VOLUME    = 15;   // 0 a 15; aqui vai no maximo de proposito
const uint16_t CHAN_MIN  = 9;    //  87,9 MHz
const uint16_t CHAN_MAX  = 209;  // 107,9 MHz
const uint8_t  CHAN_STEP = 2;    // 200 kHz, que e o passo do plano brasileiro
const uint16_t PARADA_MS = 2000; // tempo em cada canal durante a varredura
const uint16_t ESCUTA_MS = 30000;// tempo parado no canal mais forte, no fim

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
  Serial.println(F("=== TESTE DO RADIO SOZINHO ==="));
  Serial.println(F("# audio ligado, volume 15, softmute desligado"));
  Serial.println(F("# grade brasileira: 87,9 a 107,9 MHz, decimos impares"));

  pinMode(13, OUTPUT);

  // Solta o barramento antes de comecar, caso o reinicio tenha pego um
  // modulo no meio de um byte e deixado o SDA preso em nivel baixo.
  pinMode(A5, OUTPUT);
  for (uint8_t i = 0; i < 9; i++) {
    digitalWrite(A5, HIGH); delayMicroseconds(6);
    digitalWrite(A5, LOW);  delayMicroseconds(6);
  }
  pinMode(A5, INPUT);

  Wire.begin();
  Wire.setWireTimeout(25000, true);
  Wire.clearWireTimeoutFlag();
  // Os pull-ups internos do AVR sao de 5 V e o barramento e de 3,3 V.
  // Tem que desligar, e tem que ser depois do Wire.begin().
  digitalWrite(SDA, LOW);
  digitalWrite(SCL, LOW);

  Wire.beginTransmission(RDA_SEQ_ADDR);   // soft reset
  Wire.write(0x00); Wire.write(0x02);
  const uint8_t erroReset = Wire.endTransmission();
  delay(50);

  Serial.print(F("# soft reset: "));
  Serial.println(erroReset == 0 ? F("ok") : F("NINGUEM RESPONDEU EM 0x10"));

  uint16_t id = 0;
  if (leId(id)) {
    Serial.print(F("# ID do chip: 0x"));
    Serial.println(id, HEX);
    if (id != 0x5804 && id != 0x5808)
      Serial.println(F("# ATENCAO: esperava 0x5804 ou 0x5808"));
  } else {
    Serial.println(F("# ID do chip: NAO CONSEGUI LER"));
  }
}

void loop() {
  uint8_t  melhorRssi  = 0;
  uint16_t melhorCanal = CHAN_MIN;
  uint8_t  quantasFm   = 0;

  Serial.println();
  Serial.println(F("--- varrendo a banda ---"));

  for (uint16_t c = CHAN_MIN; c <= CHAN_MAX; c += CHAN_STEP) {
    digitalWrite(13, !digitalRead(13));
    sintoniza(c);
    if (!radioOk) {
      Serial.println(F("radio parou de responder no I2C"));
      delay(1000);
      return;
    }
    esperaSintonia();
    delay(PARADA_MS);

    uint16_t a, b;
    if (!rdaRead(a, b)) { Serial.println(F("leitura falhou")); continue; }
    const uint8_t rssi    = (b >> 9) & 0x7F;
    const bool    fm      = (b & 0x0100) != 0;
    const bool    estereo = (a & 0x0400) != 0;

    if (fm) quantasFm++;
    if (rssi > melhorRssi) { melhorRssi = rssi; melhorCanal = c; }

    imprimeCanal(c, rssi, fm, estereo);
  }

  Serial.println(F("--- fim da varredura ---"));
  Serial.print(F("# canais marcados como emissora: "));
  Serial.println(quantasFm);
  Serial.print(F("# sinal mais forte: "));
  Serial.print(melhorRssi);
  Serial.print(F(" em "));
  Serial.print((870 + melhorCanal) / 10);
  Serial.print('.');
  Serial.println((870 + melhorCanal) % 10);

  Serial.println(F("# parando 30 s nesse canal para voce ouvir"));
  sintoniza(melhorCanal);
  esperaSintonia();
  delay(ESCUTA_MS);
}
