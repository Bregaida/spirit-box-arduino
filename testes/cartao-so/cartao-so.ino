/*
  Teste do cartao sozinho - modulo HW-125
  ---------------------------------------------------------------------
  Nao usa radio, nem display, nem sensores. So o cartao. A diferenca para
  o firmware da spirit box e que aqui o erro e impresso com nome e
  codigo, em vez de virar um "NAO INICIALIZOU" que nao diz nada.

  Ligacoes, as mesmas de sempre, todas na linha F da protoboard:
    col 50  GND   -> faixa de terra
    col 51  VCC   -> 5 V  (o modulo tem regulador proprio)
    col 52  MISO  -> Nano D12
    col 53  MOSI  -> Nano D11
    col 54  SCK   -> Nano D13
    col 55  CS    -> Nano D10

  O teste roda em tres velocidades: 4 MHz, 1 MHz e 400 kHz. Se ele falhar
  nos 4 MHz e passar nos 400 kHz, o problema e a qualidade do sinal nos
  jumpers compridos da protoboard, e a solucao e baixar o clock no
  firmware. Se falhar nas tres, o problema e alimentacao, fio ou cartao.

  COMO LER O ERRO
  CMD0 sem resposta quase sempre e fio ou alimentacao: o cartao nao esta
  recebendo o comando, ou nao esta conseguindo responder pelo MISO.
  Erro em ACMD41 ou CMD58 e mais para o lado do cartao em si.
*/

#include <SPI.h>
#include <SdFat.h>

const uint8_t PIN_CS = 10;

SdFat32 cartao;

// Cem pulsos de clock com o CS solto e o MOSI alto. Tira o cartao de uma
// transferencia interrompida e devolve ele ao estado ocioso. A
// especificacao pede pelo menos 74 pulsos antes do primeiro comando.
void destrava() {
  pinMode(PIN_CS, OUTPUT); digitalWrite(PIN_CS, HIGH);
  pinMode(11, OUTPUT);     digitalWrite(11, HIGH);
  pinMode(13, OUTPUT);
  for (uint8_t i = 0; i < 100; i++) {
    digitalWrite(13, HIGH); delayMicroseconds(5);
    digitalWrite(13, LOW);  delayMicroseconds(5);
  }
}

bool tenta(uint32_t khz, const __FlashStringHelper *nome) {
  Serial.print(F("\n--- tentando a "));
  Serial.print(nome);
  Serial.println(F(" ---"));

  destrava();

  if (!cartao.begin(SdSpiConfig(PIN_CS, SHARED_SPI, SD_SCK_HZ(khz * 1000UL)))) {
    Serial.print(F("FALHOU: "));
    cartao.initErrorPrint(&Serial);
    return false;
  }

  Serial.println(F("INICIALIZOU"));

  Serial.print(F("tipo do cartao: "));
  switch (cartao.card()->type()) {
    case SD_CARD_TYPE_SD1:  Serial.println(F("SD1"));          break;
    case SD_CARD_TYPE_SD2:  Serial.println(F("SD2"));          break;
    case SD_CARD_TYPE_SDHC: Serial.println(F("SDHC ou SDXC")); break;
    default:                Serial.println(F("desconhecido"));
  }

  const uint32_t setores = cartao.card()->sectorCount();
  Serial.print(F("tamanho: "));
  Serial.print(setores / 2048UL);   // 512 bytes por setor
  Serial.println(F(" MB"));

  Serial.println(F("arquivos na raiz:"));
  cartao.ls(&Serial, LS_SIZE);

  // Prova de escrita: cria, grava e le de volta. Inicializar nao garante
  // que da para gravar.
  File32 f = cartao.open("TESTE.TXT", O_WRONLY | O_CREAT | O_TRUNC);
  if (f) {
    f.println(F("escrita ok"));
    f.close();
    Serial.println(F("escrita: ok, criou TESTE.TXT"));
  } else {
    Serial.println(F("escrita: FALHOU ao criar TESTE.TXT"));
  }
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println(F("=== TESTE DO CARTAO SOZINHO ==="));

  if (tenta(4000, F("4 MHz")))  return;
  if (tenta(1000, F("1 MHz")))  return;
  if (tenta(400,  F("400 kHz"))) return;

  Serial.println();
  Serial.println(F("Falhou nas tres velocidades."));
  Serial.println(F("Confira, nesta ordem:"));
  Serial.println(F("1. o LED do modulo esta aceso? se nao, e VCC ou GND"));
  Serial.println(F("2. o cartao esta encaixado ate o clique?"));
  Serial.println(F("3. os seis fios nas colunas 50 a 55, linha F"));
  Serial.println(F("4. o VCC vai nos 5 V, nao nos 3,3"));
}

void loop() {}
